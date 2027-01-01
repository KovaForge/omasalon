#include "voice.h"
#include <QJsonObject>
#include <QRandomGenerator>
#include <algorithm>

// So much is remembered of what happened and of what was said.
static constexpr int Happened = 5, Said = 4;
// Strands taken by one stroke that make a big cut.
static constexpr int BigCut = 30;

// These follow the visit: they wait only for the sentence before them to end. The rest also keeps the pause.
static bool ofTheVisit(const QString &moment) {
    return moment == "greet" || moment == "done" || moment == "mirror" || moment == "bye";
}

// How long after its time a sentence may still be said.
static int lasts(const QString &moment) {
    return moment == "mirror" || moment == "bye" ? 6000 : 12000;
}

Voice::Voice(const QString &folder, const QUrl &service, const QVariantMap &known, QObject *parent)
    : QObject(parent), speaker_(new Speaker(folder, service)), known_(known) {
    qRegisterMetaType<talk::Facts>("talk::Facts");
    qRegisterMetaType<std::vector<qint16>>("std::vector<qint16>");
    clock_.start();
    tick_.setInterval(100);
    lull_.setSingleShot(true);
    connect(&tick_, &QTimer::timeout, this, &Voice::tick);
    connect(&lull_, &QTimer::timeout, this, &Voice::idle);
    speaker_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, speaker_, &QObject::deleteLater);
    connect(this, &Voice::wanted, speaker_, &Speaker::fetch);
    connect(this, &Voice::missed, speaker_, &Speaker::recall);
    connect(this, &Voice::keyGiven, speaker_, &Speaker::saveKey);
    connect(this, &Voice::keyTaken, speaker_, &Speaker::removeKey);
    connect(this, &Voice::limitGiven, speaker_, &Speaker::setLimit);
    connect(speaker_, &Speaker::stands, this, [this](bool key, int used, int limit) {
        const bool arrived = key && !key_;
        key_ = key;
        used_ = used;
        limit_ = limit;
        emit changed();
        if (arrived) // a key that was just given: the visitor in the chair gets words too
            seated();
    });
    connect(speaker_, &Speaker::ready, this,
            [this](const QString &visitor, const QString &shelf, const QString &wish, const QString &text,
                   const std::vector<qint16> &sound) {
                ready_.insert(visitor + '/' + shelf, {wish, text, sound});
                // Still in time for the visitor in the chair, who has not asked for anything yet.
                if (shelf == "greet" && wisher_ && chair_ && wisher_->showing().isEmpty() && !wisher_->greeted()
                    && chair_->character().value("name") == visitor && wish != wisher_->before() && wisher_->offers().contains(wish))
                    wisher_->ask(wish);
                tick();
            });
    connect(speaker_, &Speaker::done, this, [this](const talk::Facts &f) { asked_.remove(f.name + '/' + f.shelf()); });
    thread_.setObjectName("omasalon-voice");
    thread_.start(QThread::LowPriority);
    QMetaObject::invokeMethod(speaker_, &Speaker::report);
}

Voice::~Voice() {
    thread_.quit();
    thread_.wait();
}

void Voice::follow(Chair *chair, Wisher *wisher, Door *door, Sounds *sounds) {
    chair_ = chair;
    wisher_ = wisher;
    door_ = door;
    sounds_ = sounds;
    // After the wisher, which has forgotten the last visitor's wish and judged the last stroke by then.
    connect(chair, &Chair::characterChanged, this, &Voice::seated);
    connect(chair, &Chair::used, this, &Voice::worked);
    connect(chair, &Chair::stopped, this, &Voice::stopped);
    connect(chair, &Chair::undone, this, &Voice::undone);
    connect(chair, &Chair::busyChanged, this, [this] {
        if (chair_->busy())
            began();
        else if (key_)
            lull_.start(lull); // also after a stroke that changed nothing
    });
    connect(wisher, &Wisher::showingChanged, this, &Voice::shown);
    seated();
}

void Voice::removeKey() {
    ready_.clear();
    waiting_.reset();
    if (sounds_)
        sounds_->say({});
    emit keyTaken();
}

talk::Facts Voice::facts(const QVariantMap &visitor, const QString &moment, const QString &news, const QStringList &wishes) const {
    talk::Facts f;
    f.name = visitor.value("name").toString();
    f.sex = visitor.value("voice").toMap().value("sex").toString();
    f.age = visitor.value("voice").toMap().value("age").toString();
    f.character = visitor.value("character").toString();
    f.moment = moment;
    f.news = news;
    f.wishes = wishes;
    f.said = said_.value(f.name);
    // What was done and how far it has come belong to the one in the chair, not to who comes next.
    if (wisher_ && f.name == who_.value("name").toString()) {
        wisher_->progress(f.brushed, f.shorter, f.curlier, f.colour);
        f.happened = happened_;
    }
    return f;
}

void Voice::fetch(const QVariantMap &visitor, const QString &moment, const QStringList &wishes, const QString &news) {
    const talk::Facts f = facts(visitor, moment, news, wishes);
    const QString at = f.name + '/' + f.shelf();
    const auto voice = talk::voiceFor(visitor, known_);
    if (!key_ || !voice || wishes.isEmpty() || asked_.contains(at) || muted())
        return;
    asked_.insert(at);
    emit wanted(f, *voice, wishes[QRandomGenerator::global()->bounded(int(wishes.size()))]);
}

// Fetched before its time, once in a visit.
void Voice::ahead(const char *moment) {
    if (!wisher_ || wisher_->wish().isEmpty() || once_.contains(moment) || once_.contains(QStringLiteral("ahead ") + moment)
        || !key_ || muted())
        return;
    once_.insert(QStringLiteral("ahead ") + moment);
    fetch(who_, moment, {wisher_->wish()});
}

void Voice::want(const QString &moment, const QString &news) {
    if (!key_ || muted() || who_.isEmpty() || !wisher_ || wisher_->wish().isEmpty())
        return;
    // A remark does not push aside the hello, done or goodbye that is waiting.
    if (waiting_ && ofTheVisit(waiting_->moment) && !ofTheVisit(moment))
        return;
    const qint64 now = clock_.elapsed();
    waiting_ = Waiting{who_.value("name").toString(), moment, news, chair_ ? chair_->tool() : QString(), now, now + lasts(moment), false};
    const QString at = waiting_->visitor + '/' + (moment == "react" ? "react-" + news : moment);
    const auto it = ready_.constFind(at);
    const bool tied = moment == "greet" || moment == "nearly" || moment == "done";
    if (it == ready_.constEnd() || (tied && it->wish != wisher_->wish()))
        fetch(who_, moment, {wisher_->wish()}, news);
    tick_.start();
    tick();
}

// Says what is waiting, if its time has come, or lets it go.
void Voice::tick() {
    const qint64 now = clock_.elapsed();
    if (!waiting_ || muted() || now > waiting_->until) {
        waiting_.reset();
        tick_.stop();
        return;
    }
    const Waiting w = *waiting_;
    const QString shelf = w.moment == "react" ? "react-" + w.news : w.moment;
    auto it = ready_.find(w.visitor + '/' + shelf);
    // The wish of the one who is leaving is gone with them.
    const bool tied = w.moment == "greet" || w.moment == "nearly" || w.moment == "done";
    if (it != ready_.end() && tied && wisher_ && it->wish != wisher_->wish()) {
        ready_.erase(it); // words for another wish: ask for this one's
        asked_.remove(w.visitor + '/' + shelf); // that request is over, although its done() is still to come
        fetch(who_, w.moment, {wisher_->wish()}, w.news);
        return;
    }
    if (it == ready_.end()) {
        // The mirror and the goodbye are over in a moment: a kept one stands in at once.
        const int wait = w.moment == "mirror" || w.moment == "bye" ? 0 : patience;
        if (!w.recalled && now - w.since >= wait && w.visitor == who_.value("name").toString()) {
            waiting_->recalled = true;
            emit missed(facts(who_, w.moment, w.news, {wisher_ ? wisher_->wish() : QString()}));
        }
        return;
    }
    if ((chair_ && chair_->busy()) || now < until_ + (ofTheVisit(w.moment) ? gap : rest))
        return;
    const Ready words = *it;
    ready_.erase(it);
    waiting_.reset();
    tick_.stop();
    until_ = now + qint64(words.sound.size()) * 1000 / Mixer::Rate;
    QStringList &said = said_[w.visitor];
    said << words.text;
    while (said.size() > Said)
        said.removeFirst();
    if (sounds_)
        sounds_->say(words.sound);
    emit spoke(w.visitor, w.moment, words.text);
    if (!lull_.isActive())
        lull_.start(lull);
}

// Nothing has happened for a while: a kind word for the hairdresser, or a question to play with.
void Voice::idle() {
    if (!chair_ || !wisher_ || chair_->busy() || wisher_->wish().isEmpty() || once_.contains("done") || once_.contains("left"))
        return;
    const qint64 soon = until_ + rest - clock_.elapsed(); // until the pause is over
    if (waiting_ || soon > 0) {
        lull_.start(soon > 0 ? int(soon) : lull);
        return;
    }
    const char *what = strokes_ >= 2 && !once_.contains("compliment") ? "compliment" : !once_.contains("ask") ? "ask" : nullptr;
    if (!what)
        return;
    once_.insert(what);
    want(what);
}

// Somebody sits down. Their hello may have been fetched while the last one was here; the next one's is fetched now.
void Voice::seated() {
    if (!chair_ || !wisher_ || !door_ || !key_ || chair_->character().isEmpty())
        return;
    const QString name = chair_->character().value("name").toString();
    who_ = chair_->character();
    happened_ = {};
    once_.clear();
    strokes_ = 0;
    lull_.stop();
    if (waiting_ && waiting_->moment != "bye" && waiting_->moment != "mirror")
        waiting_.reset();
    const QVariantMap next = door_->visitor(door_->peek()).value("visitor").toMap();
    // Of earlier words only the hello and the goodbye that is still to come are kept.
    const QString leaving = waiting_ ? waiting_->visitor + '/' + waiting_->moment : QString();
    for (auto i = ready_.begin(); i != ready_.end();)
        i = i.key() == name + "/greet" || i.key() == leaving ? std::next(i) : ready_.erase(i);
    const auto greet = ready_.constFind(name + "/greet");
    QStringList offers = wisher_->offers();
    offers.removeAll(wisher_->before());
    if (greet != ready_.constEnd() && offers.contains(greet->wish)) {
        if (!wisher_->greeted())
            wisher_->ask(greet->wish);
    } else {
        fetch(who_, "greet", offers);
    }
    Chair other; // only to see what can be asked of that hair
    other.setCharacter(next);
    QStringList later = wisher_->offersFor(other);
    later.removeAll(wisher_->wish());
    fetch(next, "greet", later);
}

void Voice::shown() {
    const QString showing = wisher_->showing();
    if (showing.isEmpty() || !key_)
        return;
    const QString moment = showing == "wish" ? "greet" : showing;
    // Each is said once. A bubble that comes back is only a picture.
    if (!once_.contains(moment)) {
        once_.insert(moment);
        want(moment);
    }
    if (moment != "greet") {
        ahead("mirror");
        ahead("bye");
    }
}

// A new stroke. With another tool, what was to be said about the last one is old. With the same one, it is still true,
// and waits for the finger to lift.
void Voice::began() {
    lull_.stop();
    if (waiting_ && !ofTheVisit(waiting_->moment) && chair_->tool() != waiting_->tool)
        forget();
}

// Drops a remark that is waiting, and any words about a moment that has passed.
void Voice::forget() {
    if (waiting_ && !ofTheVisit(waiting_->moment))
        waiting_.reset();
    const QString name = who_.value("name").toString() + '/';
    for (auto i = ready_.begin(); i != ready_.end();)
        i = i.key().startsWith(name + "react-") || i.key() == name + "ask" ? ready_.erase(i) : std::next(i);
}

void Voice::worked(const QString &tool, bool first, int strands, qreal moved) {
    if (first) {
        pieces_ = places_ = 0;
        way_ = 0;
        sum_ = {};
    }
    if (tool == "cut" ? strands <= 0 : strands < 0) // it changed nothing
        return;
    pieces_ += std::max(strands, 0);
    way_ += moved;
    sum_ += chair_->at();
    places_++;
}

void Voice::happen(const QJsonObject &what) {
    happened_.append(what);
    while (happened_.size() > Happened)
        happened_.removeFirst();
}

void Voice::stopped(const QString &tool, bool cancelled) {
    if (cancelled || !places_ || !wisher_)
        return;
    strokes_++;
    const QPointF at = sum_ / places_;
    // The visitor faces the child: what is on the left of the screen is on their right.
    const QString side = at.y() < -90 ? "top" : at.x() < -40 ? "right" : at.x() > 40 ? "left" : "middle";
    const bool little = tool == "cut" ? pieces_ < 12 : way_ < 150, lot = tool == "cut" ? pieces_ >= BigCut : way_ >= 600;
    static const QMap<QString, QString> did{{"cut", "cut"}, {"colour", "coloured"}, {"curl", "curled"},
                                            {"straighten", "straightened"}, {"brush", "brushed"}, {"grow", "grew back"}};
    QJsonObject what{{"did", did.value(tool, tool)}, {"side", side}, {"amount", little ? "a little" : lot ? "a lot" : "some"}};
    const QString colour = tool == "colour" ? talk::colourName(chair_->property("colour").value<QColor>().name()) : QString();
    if (!colour.isEmpty())
        what["colour"] = colour;
    happen(what);
    places_ = 0;

    if (wisher_->wish().isEmpty() || !key_)
        return;
    // Something new, and never once the wish is met.
    QString news;
    if (!colour.isEmpty() && !talk::spoken(wisher_->wish()).split('+').contains(colour) && !once_.contains("colour " + colour)) {
        once_.insert("colour " + colour);
        news = "colour " + colour; // a shelf for each: words about green are not said of pink
    } else if (tool == "cut" && lot && !once_.contains("cut")) {
        once_.insert("cut");
        news = "cut";
    } else if (tool == "curl" && !once_.contains("curls")) {
        once_.insert("curls");
        news = "curls";
    }
    if (!news.isEmpty() && !once_.contains("done"))
        want("react", news);
    // From the first stroke on, so that they know something of what the child does.
    ahead("nearly");
    ahead("done");
    ahead("compliment");
    if (strokes_ >= 3) {
        ahead("mirror");
        ahead("bye");
    }
}

void Voice::undone() {
    happen({{"did", "undo"}});
    lull_.stop();
    forget(); // what it was about may be gone
    if (!once_.contains("undo") && !once_.contains("done")) {
        once_.insert("undo");
        want("react", "undo");
    }
}

// Done was a mistake: the goodbye is not said.
void Voice::stay() {
    if (waiting_ && (waiting_->moment == "mirror" || waiting_->moment == "bye"))
        waiting_.reset();
}
