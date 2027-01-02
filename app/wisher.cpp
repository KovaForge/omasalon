#include "wisher.h"
#include <QColor>
#include <QRandomGenerator>
#include <QVariantMap>
#include <algorithm>

// Milliseconds. A visitor speaks rarely: at the start, after a pause in the work, and when the wish is met.
static constexpr int Greet = 1200, Pause = 5000, Quiet = 14000, Long = 7000, Short = 4000;

Wisher::Wisher(QObject *parent) : QObject(parent) {
    for (QTimer *t : {&greeting_, &pause_, &gone_, &quiet_})
        t->setSingleShot(true);
    connect(&greeting_, &QTimer::timeout, this, &Wisher::greet);
    connect(&pause_, &QTimer::timeout, this, &Wisher::remind);
    connect(&gone_, &QTimer::timeout, this, &Wisher::hide);
}

void Wisher::setChair(Chair *chair) {
    if (chair_ == chair)
        return;
    if (chair_)
        chair_->disconnect(this);
    chair_ = chair;
    if (chair) {
        connect(chair, &Chair::characterChanged, this, &Wisher::forget);
        connect(chair, &Chair::stopped, this, [this](const QString &, bool cancelled) { if (!cancelled) worked(); });
        connect(chair, &Chair::undone, this, &Wisher::worked);
        connect(chair, &Chair::busyChanged, this, [this] {
            if (chair_->busy()) { // the visitor waits while a tool is in use
                pause_.stop();
                hide();
            } else if (awake_ && greeted_ && !told_) { // also after a touch that the system took away
                pause_.start(paced(Pause));
            }
        });
    }
    emit chairChanged();
}

void Wisher::setAwake(bool awake) {
    if (awake_ == awake)
        return;
    awake_ = awake;
    if (!awake) {
        greeting_.stop();
        pause_.stop();
        hide();
    } else if (!greeted_) {
        greeting_.start(paced(Greet));
    } else {
        pause_.start(paced(Pause));
    }
    emit awakeChanged();
}

// Somebody new sits down.
void Wisher::forget() {
    hide();
    pause_.stop();
    quiet_.stop();
    if (!wish_.isEmpty())
        before_ = wish_;
    wish_.clear();
    found({});
    greeted_ = told_ = false;
    if (awake_)
        greeting_.start(paced(Greet));
    emit wishChanged();
}

std::vector<salon_Want> Wisher::wants(const QString &wish) {
    std::vector<salon_Want> out;
    for (const QString &part : wish.split('+')) {
        const QStringList names{"brush", "shorter", "curly", "straight"};
        const qsizetype at = names.indexOf(part);
        if (at >= 0)
            out.push_back({unsigned(at + 1), 0});
        else if (part.size() == 7 && part.startsWith('#') && QColor::isValidColorName(part))
            out.push_back({5, QColor(part).rgb() & 0xffffff});
        else
            return {};
    }
    return out.size() <= 2 ? out : std::vector<salon_Want>();
}

bool Wisher::ask(const QString &wish) {
    if (wants(wish).empty())
        return false;
    wish_ = wish;
    told_ = false;
    emit wishChanged();
    return true;
}

void Wisher::change(const QString &wish) {
    if (wish == wish_ || !ask(wish))
        return;
    judge(); // another wish may find a colour missing
    greeted_ = true;
    greeting_.stop();
    pause_.stop();
    if (chair_ && !chair_->busy())
        show("wish", Long);
}

QStringList Wisher::offers() const { return chair_ ? offersFor(*chair_) : QStringList(); }

void Wisher::progress(int &brushed, int &shorter, int &curlier, int &colour) const {
    salon_Verdict v{};
    const auto all = wants(wish_);
    if (!chair_ || all.empty() || chair_->core().judge(all, v) != Core::Ok)
        return;
    for (size_t i = 0; i < all.size(); i++) {
        const int done = std::clamp(int(v.done[i] * 100), 0, 100);
        (all[i].what == 1 ? brushed : all[i].what == 2 ? shorter : all[i].what == 5 ? colour : curlier) = done;
    }
}

QStringList Wisher::offersFor(const Chair &chair) const {
    auto fits = [&chair](const QString &wish) {
        salon_Verdict v{};
        const auto parts = wants(wish);
        if (chair.core().judge(parts, v) != Core::Ok || !v.possible)
            return false;
        // Who comes back may have some of it already: not asked again.
        for (size_t i = 0; i < parts.size(); i++)
            if (v.done[i] >= 1)
                return false;
        return true;
    };
    QStringList out;
    for (const char *one : {"brush", "shorter", "curly", "straight"})
        if (fits(one))
            out << one;
    for (const QString &c : colours_) {
        const QString colour = c.toLower();
        if (!fits(colour))
            continue;
        out << colour;
        for (const QString &both : {"brush+" + colour, "shorter+" + colour})
            if (fits(both))
                out << both;
    }
    return out;
}

void Wisher::greet() {
    if (!chair_)
        return;
    greeted_ = true;
    if (wish_.isEmpty()) {
        QStringList all = offers();
        all.removeAll(before_);
        if (all.isEmpty())
            return;
        // The tools first, then the colours: without this, twelve jars would crowd out everything else.
        QStringList tools, colours;
        for (const QString &w : std::as_const(all))
            (w.contains('#') ? colours : tools) << w;
        QRandomGenerator *dice = QRandomGenerator::global();
        const QStringList &from = tools.isEmpty() || (!colours.isEmpty() && dice->bounded(2)) ? colours : tools;
        ask(from.at(dice->bounded(int(from.size()))));
    }
    if (!chair_->busy()) // a child who is at work already sees it in the first pause
        show("wish", Long);
}

int Wisher::judge() {
    salon_Verdict v{};
    if (!chair_ || wish_.isEmpty() || chair_->core().judge(wants(wish_), v) != Core::Ok)
        return 0;
    static const char *const places[] = {"", "long-left", "long-right", "long-lock", "bare-left", "bare-right", "bare-patch"};
    found(v.place < std::size(places) ? places[v.place] : "");
    return int(v.state);
}

void Wisher::found(const QString &uneven) {
    if (uneven_ == uneven)
        return;
    uneven_ = uneven;
    emit unevenChanged();
}

// A stroke has ended, or one was taken back.
void Wisher::worked() {
    if (!awake_ || wish_.isEmpty())
        return;
    greeting_.stop(); // a child who is busy already is not greeted any more
    greeted_ = true;
    if (judge() < 2) {
        pause_.start(paced(Pause));
    } else if (!told_) {
        told_ = true;
        pause_.stop();
        show("done", Short);
        emit fulfilled();
    }
}

void Wisher::remind() {
    if (!awake_ || told_ || wish_.isEmpty() || !chair_ || chair_->busy())
        return;
    if (quiet_.isActive()) {
        pause_.start(quiet_.remainingTime());
        return;
    }
    show(judge() == 1 ? "nearly" : "wish", Short);
}

void Wisher::show(const QString &what, int milliseconds) {
    if (!what.isEmpty()) {
        gone_.start(paced(milliseconds));
        quiet_.start(paced(Quiet));
    } else {
        gone_.stop();
    }
    if (showing_ == what)
        return;
    showing_ = what;
    emit showingChanged();
}

QVariantList Wisher::parts() const {
    static const char *const icons[] = {"brush.svg", "scissors.svg", "curler.svg", "straightener.svg"};
    QVariantList out;
    for (const salon_Want &w : wants(wish_))
        out << (w.what < 5 ? QVariantMap{{"icon", icons[w.what - 1]}}
                           : QVariantMap{{"colour", QColor::fromRgb(w.colour).name()}});
    return out;
}
