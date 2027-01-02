#pragma once
// The visitors' voices, as the window sees them: it tells the speaker what is going on, and says when a sentence
// may be heard. Never two at once, a pause between them, nothing starts during a stroke, and a sentence whose time
// has passed is dropped. Without a key, or while the sound is off, nothing here does anything.
//
// With the switch behind the cog on, the child can also talk: the button is held or tapped, the helper writes down
// what it heard, the device checks it (heard.h), and only then is the visitor's answer asked for.
#include <QElapsedTimer>
#include <QMap>
#include <QPointer>
#include <QSet>
#include <QThread>
#include <QTimer>
#include <QVariantMap>
#include <optional>
#include "chair.h"
#include "door.h"
#include "ear.h"
#include "sounds.h"
#include "speaker.h"
#include "wisher.h"

class Voice : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool key READ hasKey NOTIFY changed)
    Q_PROPERTY(int used READ used NOTIFY changed)
    Q_PROPERTY(int limit READ limit NOTIFY changed)
    Q_PROPERTY(bool talking READ talking NOTIFY changed)  // the switch behind the cog
    Q_PROPERTY(bool earHere READ earHere NOTIFY changed)  // the speech helper's package is installed
    // The talk button: "" (not there), "loading", "ready", "tired" (the day's sentences are used up) or "listening".
    Q_PROPERTY(QString mic READ mic NOTIFY changed)
    Q_PROPERTY(int loudness READ loudness NOTIFY loudnessChanged) // 0 to 9, while listening
    Q_PROPERTY(QString picture READ picture NOTIFY changed)       // in the bubble: "", "dots", "ear" or "heart"
public:
    // `known` is data/voices.json.
    Voice(const QString &folder, const QUrl &service, const QVariantMap &known, QObject *parent = nullptr);
    ~Voice() override;
    void follow(Chair *chair, Wisher *wisher, Door *door, Sounds *sounds);
    // The speech helper's program and the list of words that may be sent. Without this there is no talking.
    void hearing(const QString &program, const QString &words);
    Ear *ear() const { return ear_.get(); }

    bool talking() const { return talking_; }
    bool earHere() const { return ear_ && ear_->installed(); }
    QString mic() const;
    int loudness() const { return loudness_; }
    QString picture() const { return picture_; }
    Q_INVOKABLE void setTalking(bool on) { emit talkingGiven(on); }
    Q_INVOKABLE void press();   // the button goes down
    Q_INVOKABLE void release(); // and up: let go at once, it was a tap
    Q_INVOKABLE void cancel();  // listening ends, and any answer on its way is not heard
    Q_INVOKABLE void awake(bool on); // the window is the one in front

    bool hasKey() const { return key_; }
    int used() const { return used_; }
    int limit() const { return limit_; }
    Q_INVOKABLE void saveKey(const QString &key) { emit keyGiven(key); }
    Q_INVOKABLE void removeKey();
    Q_INVOKABLE void setLimit(int limit) { emit limitGiven(limit); }
    // The end of a visit: the look in the mirror, the way out, and Done taken back.
    Q_INVOKABLE void look() { cancel(); want("mirror"); }
    Q_INVOKABLE void leave() { want("bye"); }
    Q_INVOKABLE void stay();

    // Milliseconds; the tests are in a hurry. `rest` lies between two sentences; `gap` is all that the hello, done,
    // mirror and goodbye wait; after `lull` without a stroke the visitor may say something by themselves; after
    // `patience` a kept sentence stands in for a new one that has not come.
    int rest = 10000, gap = 500, lull = 7000, patience = 3500;
    // Of talking: a press up to `tap` long is a tap; after `think` without an answer the visitor says so, after
    // `giveUp` it is dropped; a picture without a sentence stays for `shown`; the helper ends `left` after the
    // window was left.
    int tap = 400, think = 1500, giveUp = 9000, shown = 3000, left = 60000;

signals:
    void changed();
    void wanted(const talk::Facts &facts, const QString &voice, const QString &fallback);
    void missed(const talk::Facts &facts);
    void keyGiven(const QString &key);
    void keyTaken();
    void limitGiven(int limit);
    void talkingGiven(bool on);
    void asked(int id, const talk::Facts &facts, const QString &voice);
    void dropped(int id);
    void phraseWanted(int which, const QString &visitor, const QString &voice);
    void loudnessChanged();
    void nodded(); // the visitor has heard
    void spoke(const QString &visitor, const QString &moment, const QString &text); // it is being heard now

private:
    struct Ready {
        QString wish, text;
        std::vector<qint16> sound;
    };
    struct Waiting {
        QString visitor, moment, news, tool; // `tool`: what was in hand when it was wanted
        qint64 since = 0, until = 0;
        bool recalled = false;
        QString uneven; // the hair as it was when this was wanted
    };
    talk::Facts facts(const QVariantMap &visitor, const QString &moment, const QString &news, const QStringList &wishes) const;
    void fetch(const QVariantMap &visitor, const QString &moment, const QStringList &wishes, const QString &news = {});
    void ahead(const char *moment);
    void want(const QString &moment, const QString &news = {});
    void tick();
    void idle();
    void seated();
    void shownBubble();
    void worked(const QString &tool, bool first, int strands, qreal moved);
    void stopped(const QString &tool, bool cancelled);
    void undone();
    void began();
    void forget();
    void happen(const QJsonObject &what);
    bool muted() const { return sounds_ && sounds_->muted(); }
    struct Reply {
        QString wish, text, heard; // `heard` only for an answer
        std::vector<qint16> sound;
    };
    // Somebody is being listened to, or an answer is on its way: no remark starts.
    bool conversing() const;
    void wantEar();
    void hear(const QString &said);
    void fixed(talk::Fixed which);
    void answered(int id, const QString &wish, const QString &text, const std::vector<qint16> &sound);
    void phrased(int which, const QString &visitor, const std::vector<qint16> &sound);
    void thinking();
    void gaveUp();
    void deliver();
    void speak(const std::vector<qint16> &sound);
    void drop();
    void newWish(const QString &wish);
    void show(const QString &picture, int milliseconds = 0);

    QThread thread_;
    Speaker *speaker_;
    QVariantMap known_;
    QPointer<Chair> chair_;
    QPointer<Wisher> wisher_;
    QPointer<Door> door_;
    QPointer<Sounds> sounds_;
    QMap<QString, Ready> ready_; // by visitor and shelf
    QSet<QString> asked_;        // on their way
    QMap<QString, QStringList> said_; // the last sentences of each visitor
    std::optional<Waiting> waiting_;  // what is to be said as soon as it may be
    QElapsedTimer clock_;
    qint64 until_ = -1000000;    // when the last sentence ends
    QTimer tick_, lull_;
    // This visit.
    QVariantMap who_;
    QJsonArray happened_;
    QSet<QString> once_;         // what was said or reacted to already
    int strokes_ = 0;
    // The stroke that is going on.
    int pieces_ = 0, places_ = 0;
    qreal way_ = 0;
    QPointF sum_;
    bool key_ = false;
    int used_ = 0, limit_ = talk::DefaultLimit;
    // Talking.
    std::unique_ptr<Ear> ear_;
    QSet<QString> words_;
    bool talking_ = false, away_ = false, pressing_ = false, awaiting_ = false;
    int answer_ = 0;    // the number of the last answer that was asked for
    int phrase_ = -1;   // the fixed sentence that is to be said, once it is there
    int loudness_ = 0;
    std::optional<Reply> reply_; // ready, waiting for the finger to lift or for the sentence before it
    QString heard_, last_, picture_; // `last_`: the visitor's last sentence, for a "yes"
    QJsonArray talk_;   // the last two exchanges with this visitor
    QElapsedTimer pressed_;
    QTimer think_, giveUp_, picture_gone_, delivery_, left_;
};
