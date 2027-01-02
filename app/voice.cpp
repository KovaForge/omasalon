#include "voice.h"
#include "heard.h"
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
    connect(this, &Voice::talkingGiven, speaker_, &Speaker::setTalking);
    connect(this, &Voice::asked, speaker_, &Speaker::answer);
    connect(this, &Voice::dropped, speaker_, &Speaker::drop);
    connect(this, &Voice::phraseWanted, speaker_, &Speaker::phrase);
    connect(speaker_, &Speaker::answered, this, &Voice::answered);
    connect(speaker_, &Speaker::phrased, this, &Voice::phrased);
    think_.setSingleShot(true);
    giveUp_.setSingleShot(true);
    picture_gone_.setSingleShot(true);
    left_.setSingleShot(true);
    delivery_.setInterval(100);
    connect(&think_, &QTimer::timeout, this, &Voice::thinking);
    connect(&giveUp_, &QTimer::timeout, this, &Voice::gaveUp);
    connect(&picture_gone_, &QTimer::timeout, this, [this] { show({}); });
    connect(&delivery_, &QTimer::timeout, this, &Voice::deliver);
    connect(&left_, &QTimer::timeout, this, [this] {
        away_ = true;
        wantEar();
    });
    connect(speaker_, &Speaker::stands, this, [this](bool key, int used, int limit, bool talking) {
        const bool arrived = key && !key_;
        key_ = key;
        used_ = used;
        limit_ = limit;
        const bool switched = talking != talking_;
        talking_ = talking;
        if (switched && !talking)
            cancel();
        if (arrived) // a key that was just given, or read late: the visitor in the chair gets words too
            seated();
        wantEar();
        emit changed();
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
    if (ear_) // its end is not told to a window that would ask this half-gone object how it stands
        ear_->disconnect(this);
    ear_.reset();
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
        if (ear_)
            ear_->setBusy(chair_->busy());
        if (chair_->busy())
            began();
        else if (key_)
            lull_.start(lull); // also after a stroke that changed nothing
    });
    connect(wisher, &Wisher::showingChanged, this, &Voice::shownBubble);
    if (sounds)
        connect(sounds, &Sounds::mutedChanged, this, [this] {
            if (muted())
                cancel();
            emit changed();
        });
    seated();
}

void Voice::removeKey() {
    cancel();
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
        f.uneven = wisher_->uneven();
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
    if (conversing() && !ofTheVisit(moment))
        return;
    // A remark does not push aside the hello, done or goodbye that is waiting.
    if (waiting_ && ofTheVisit(waiting_->moment) && !ofTheVisit(moment))
        return;
    const qint64 now = clock_.elapsed();
    waiting_ = Waiting{who_.value("name").toString(), moment, news, chair_ ? chair_->tool() : QString(), now, now + lasts(moment), false,
                       wisher_->uneven()};
    const QString at = waiting_->visitor + '/' + talk::shelfOf(moment, news, waiting_->uneven);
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
    if (conversing()) { // the hello, done and goodbye wait; remarks were dropped at the press
        waiting_->until = std::max(waiting_->until, now + lasts(waiting_->moment));
        return;
    }
    // The hair of the one in the chair may have been evened out, or the other way, since this was wanted.
    if (wisher_ && waiting_->visitor == who_.value("name").toString() && waiting_->uneven != wisher_->uneven()) {
        const bool other = talk::shelfOf(waiting_->moment, waiting_->news, waiting_->uneven)
            != talk::shelfOf(waiting_->moment, waiting_->news, wisher_->uneven());
        waiting_->uneven = wisher_->uneven();
        if (other) {
            waiting_->since = now;
            waiting_->recalled = false;
            fetch(who_, waiting_->moment, {wisher_->wish()}, waiting_->news);
        }
    }
    const Waiting w = *waiting_;
    const QString shelf = talk::shelfOf(w.moment, w.news, w.uneven);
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
    last_ = words.text;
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
    if (!chair_ || !wisher_ || chair_->busy() || conversing() || wisher_->wish().isEmpty() || once_.contains("done")
        || once_.contains("left"))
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
    cancel();
    if (name != who_.value("name").toString()) {
        talk_ = {};
        last_.clear();
        if (ear_)
            ear_->again();
    }
    who_ = chair_->character();
    happened_ = {};
    once_.clear();
    strokes_ = 0;
    lull_.stop();
    if (waiting_ && waiting_->moment != "bye" && waiting_->moment != "mirror")
        waiting_.reset();
    const QVariantMap next = door_->visitor(door_->peek()).value("visitor").toMap();
    // Of earlier words only the hello and the goodbye that is still to come are kept.
    const QString leaving = waiting_ ? waiting_->visitor + '/' + talk::shelfOf(waiting_->moment, waiting_->news, waiting_->uneven) : QString();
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
    other.keep(chair_->looks()); // as they will arrive, not as on the first day
    other.setCharacter(next);
    QStringList later = wisher_->offersFor(other);
    later.removeAll(wisher_->wish());
    fetch(next, "greet", later);
    wantEar();
    // The key was read after the greeting had passed, or was given in the middle of a visit: say it now.
    if (strokes_ == 0 && wisher_->greeted() && !wisher_->wish().isEmpty()) {
        once_.insert("greet");
        want("greet");
    }
}

void Voice::shownBubble() {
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

void Voice::hearing(const QString &program, const QString &words) {
    words_ = heard::words(words);
    ear_ = std::make_unique<Ear>(program);
    connect(ear_.get(), &Ear::changed, this, [this] {
        const bool listening = ear_->state() == Ear::Listening;
        if (sounds_)
            sounds_->mixer().duck(listening);
        if (!listening && loudness_) {
            loudness_ = 0;
            emit loudnessChanged();
        }
        emit changed();
    });
    connect(ear_.get(), &Ear::level, this, [this](int level) {
        loudness_ = level;
        emit loudnessChanged();
    });
    connect(ear_.get(), &Ear::heard, this, &Voice::hear);
    connect(ear_.get(), &Ear::nothing, this, [this] { fixed(talk::Fixed::Pardon); });
    wantEar();
    emit changed();
}

void Voice::wantEar() {
    if (ear_)
        ear_->setWanted(key_ && talking_ && !away_ && !who_.isEmpty());
}

QString Voice::mic() const {
    if (!ear_ || !key_ || !talking_ || muted() || who_.isEmpty() || ear_->failed())
        return {};
    switch (ear_->state()) {
    case Ear::Off: return {};
    case Ear::Loading: return QStringLiteral("loading");
    case Ear::Listening: return QStringLiteral("listening");
    default: break;
    }
    // An answer stops with the last ten of the day, like other remarks.
    return limit_ - used_ < talk::Reserve ? QStringLiteral("tired") : QStringLiteral("ready");
}

bool Voice::conversing() const {
    const bool listened = ear_ && (ear_->state() == Ear::Listening || ear_->state() == Ear::Thinking);
    return listened || awaiting_ || phrase_ >= 0 || reply_;
}

void Voice::press() {
    const QString at = mic();
    if (at == "listening") { // a second tap: enough
        pressing_ = false;
        ear_->stop();
        return;
    }
    if (at != "ready" || !chair_ || chair_->busy())
        return;
    cancel(); // also words of the last press that are still to come
    if (waiting_ && !ofTheVisit(waiting_->moment))
        waiting_.reset();
    if (sounds_)
        sounds_->say({}); // the visitor falls silent: the microphone must not hear them
    until_ = clock_.elapsed();
    pressing_ = true;
    pressed_.start();
    ear_->start();
}

void Voice::release() {
    if (!pressing_)
        return;
    pressing_ = false;
    if (pressed_.elapsed() <= tap)
        ear_->tapped();
    else
        ear_->stop();
}

void Voice::cancel() {
    pressing_ = false;
    if (ear_)
        ear_->cancel();
    drop();
}

void Voice::awake(bool on) {
    if (on) {
        left_.stop();
        if (away_) {
            away_ = false;
            wantEar();
        }
    } else {
        cancel();
        left_.start(left);
    }
}

// Whatever was on its way is not heard.
void Voice::drop() {
    emit dropped(answer_);
    awaiting_ = false;
    phrase_ = -1;
    reply_.reset();
    heard_.clear();
    think_.stop();
    giveUp_.stop();
    delivery_.stop();
    show({});
}

void Voice::show(const QString &picture, int milliseconds) {
    if (milliseconds)
        picture_gone_.start(milliseconds);
    else
        picture_gone_.stop();
    if (picture_ == picture)
        return;
    picture_ = picture;
    emit changed();
}

void Voice::hear(const QString &said) {
    if (!key_ || !talking_ || muted() || who_.isEmpty() || !wisher_ || wisher_->wish().isEmpty())
        return;
    const heard::Checked checked = heard::check(said, words_);
    switch (checked.verdict) {
    case heard::Verdict::Worrying: return fixed(talk::Fixed::TellGrownUp);
    case heard::Verdict::Private: return fixed(talk::Fixed::LoveTalking);
    case heard::Verdict::Nothing: return fixed(talk::Fixed::Pardon);
    case heard::Verdict::Send: break;
    }
    const auto voice = talk::voiceFor(who_, known_);
    if (!voice)
        return;
    // The present wish first, then those that were talked about. The device decides what is possible.
    QStringList wishes = heard::wishes(checked.text, last_, wisher_->offers());
    wishes.removeAll(wisher_->wish());
    wishes.prepend(wisher_->wish());
    talk::Facts f = facts(who_, "answer", {}, wishes);
    f.heard = checked.text;
    f.talk = talk_;
    heard_ = checked.text;
    awaiting_ = true;
    emit asked(++answer_, f, *voice);
    show("dots");
    emit nodded();
    think_.start(think);
    giveUp_.start(giveUp);
}

// One of the sentences that are always the same. Until it is there, the bubble shows a picture.
void Voice::fixed(talk::Fixed which) {
    const auto voice = talk::voiceFor(who_, known_);
    if (!key_ || muted() || !voice)
        return;
    phrase_ = int(which);
    show(which == talk::Fixed::Pardon ? "ear" : "heart");
    giveUp_.start(giveUp);
    emit phraseWanted(phrase_, who_.value("name").toString(), *voice);
}

void Voice::thinking() {
    const auto voice = talk::voiceFor(who_, known_);
    if (!awaiting_ || !voice)
        return;
    phrase_ = int(talk::Fixed::Think);
    emit phraseWanted(phrase_, who_.value("name").toString(), *voice);
}

void Voice::gaveUp() {
    if (awaiting_) {
        awaiting_ = false;
        emit dropped(answer_);
        fixed(talk::Fixed::LikeItHere);
    } else {
        phrase_ = -1;
        show({});
    }
}

void Voice::answered(int id, const QString &wish, const QString &text, const std::vector<qint16> &sound) {
    if (!awaiting_ || id != answer_)
        return;
    awaiting_ = false;
    think_.stop();
    giveUp_.stop();
    phrase_ = -1;
    if (sound.empty())
        return fixed(talk::Fixed::LikeItHere);
    reply_ = Reply{wish, text, heard_, sound};
    delivery_.start();
    deliver();
}

void Voice::phrased(int which, const QString &visitor, const std::vector<qint16> &sound) {
    if (which != phrase_ || visitor != who_.value("name").toString())
        return;
    phrase_ = -1;
    if (which == int(talk::Fixed::Think)) { // the answer is still to come
        if (!sound.empty() && chair_ && !chair_->busy() && !muted())
            speak(sound);
        return;
    }
    giveUp_.stop();
    if (sound.empty())
        return show(picture_, shown); // the picture does the job
    reply_ = Reply{{}, talk::fixedSentence(talk::Fixed(which)), {}, sound};
    delivery_.start();
    deliver();
}

// Says the answer as soon as no tool is in use and nothing else is being said.
void Voice::deliver() {
    if (!reply_) {
        delivery_.stop();
        return;
    }
    if ((chair_ && chair_->busy()) || clock_.elapsed() < until_)
        return;
    const Reply reply = *reply_;
    reply_.reset();
    delivery_.stop();
    show({});
    if (muted())
        return;
    speak(reply.sound);
    if (!reply.heard.isEmpty()) { // an answer: remembered for this visit only, and never written down
        talk_.append(QJsonObject{{"hairdresser", reply.heard}, {"visitor", reply.text}});
        while (talk_.size() > 2)
            talk_.removeFirst();
        last_ = reply.text;
        heard_.clear();
        if (!reply.wish.isEmpty() && wisher_ && reply.wish != wisher_->wish())
            newWish(reply.wish);
    }
    emit spoke(who_.value("name").toString(), reply.heard.isEmpty() ? "fixed" : "answer", reply.text);
}

void Voice::speak(const std::vector<qint16> &sound) {
    until_ = clock_.elapsed() + qint64(sound.size()) * 1000 / Mixer::Rate;
    if (sounds_)
        sounds_->say(sound);
    if (!lull_.isActive())
        lull_.start(lull);
}

void Voice::newWish(const QString &wish) {
    const QString name = who_.value("name").toString() + '/';
    once_.insert("greet"); // the bubble shows it; nothing more is said
    for (const char *moment : {"nearly", "done"}) { // they come again, for the new wish
        once_.remove(moment);
        once_.remove(QStringLiteral("ahead ") + moment);
        const QString shelf = talk::shelfOf(moment, {}, wisher_->uneven());
        ready_.remove(name + shelf);
        asked_.remove(name + shelf);
        if (waiting_ && waiting_->moment == moment)
            waiting_.reset();
    }
    wisher_->change(wish);
}
