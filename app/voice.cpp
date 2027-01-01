#include "voice.h"
#include <QRandomGenerator>

Voice::Voice(const QString &folder, const QUrl &service, const QVariantMap &known, QObject *parent)
    : QObject(parent), speaker_(new Speaker(folder, service)), known_(known) {
    qRegisterMetaType<talk::Facts>("talk::Facts");
    qRegisterMetaType<std::vector<qint16>>("std::vector<qint16>");
    speaker_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, speaker_, &QObject::deleteLater);
    connect(this, &Voice::wanted, speaker_, &Speaker::fetch);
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
            [this](const QString &visitor, const QString &moment, const QString &wish, const QString &, const std::vector<qint16> &sound) {
                ready_.insert(visitor + '/' + moment, {wish, sound});
                // Still in time for the visitor in the chair, who has not asked for anything yet.
                if (moment == "greet" && wisher_ && chair_ && wisher_->showing().isEmpty() && !wisher_->greeted()
                    && chair_->character().value("name") == visitor && wish != wisher_->before() && wisher_->offers().contains(wish))
                    wisher_->ask(wish);
            });
    connect(speaker_, &Speaker::done, this, [this](const talk::Facts &f) { asked_.remove(f.name + '/' + f.moment); });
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
    // After the wisher, which has forgotten the last visitor's wish by then.
    connect(chair, &Chair::characterChanged, this, &Voice::seated);
    connect(wisher, &Wisher::showingChanged, this, &Voice::shown);
    seated();
}

void Voice::removeKey() {
    ready_.clear();
    if (sounds_)
        sounds_->say({});
    emit keyTaken();
}

void Voice::fetch(const QVariantMap &visitor, const QString &moment, const QStringList &wishes) {
    const QString name = visitor.value("name").toString(), at = name + '/' + moment;
    const auto voice = talk::voiceFor(visitor, known_);
    if (!key_ || !voice || wishes.isEmpty() || asked_.contains(at) || (sounds_ && sounds_->muted()))
        return;
    talk::Facts facts;
    facts.name = name;
    facts.sex = visitor.value("voice").toMap().value("sex").toString();
    facts.age = visitor.value("voice").toMap().value("age").toString();
    facts.moment = moment;
    facts.wishes = wishes;
    if (moment != "greet" && wisher_)
        wisher_->progress(facts.brushed, facts.shorter, facts.curlier, facts.colour);
    asked_.insert(at);
    emit wanted(facts, *voice, wishes[QRandomGenerator::global()->bounded(int(wishes.size()))]);
}

// Somebody sits down. Their wish may have been fetched while the last one was here; the next one's is fetched now.
void Voice::seated() {
    if (!chair_ || !wisher_ || !door_ || !key_ || chair_->character().isEmpty())
        return;
    const QString name = chair_->character().value("name").toString();
    ready_.remove(name + "/nearly");
    ready_.remove(name + "/done");
    const auto greet = ready_.constFind(name + "/greet");
    QStringList offers = wisher_->offers();
    offers.removeAll(wisher_->before());
    if (greet != ready_.constEnd() && offers.contains(greet->wish)) {
        if (!wisher_->greeted())
            wisher_->ask(greet->wish);
    } else {
        fetch(chair_->character(), "greet", offers);
    }
    const QVariantMap next = door_->visitor(door_->peek()).value("visitor").toMap();
    ready_.remove(next.value("name").toString() + "/greet");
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
    const QString name = chair_->character().value("name").toString();
    const QString moment = showing == "wish" ? "greet" : showing;
    const auto it = ready_.constFind(name + '/' + moment);
    // Only words that belong to the wish in the bubble. Late ones are not said at all.
    if (it != ready_.constEnd() && it->wish == wisher_->wish() && sounds_)
        sounds_->say(it->sound);
    if (showing != "done") {
        for (const char *ahead : {"nearly", "done"})
            if (!ready_.contains(name + '/' + ahead) || ready_.value(name + '/' + ahead).wish != wisher_->wish())
                fetch(chair_->character(), ahead, {wisher_->wish()});
    }
}
