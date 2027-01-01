#pragma once
// The visitors' voices, as the window sees them: it tells the speaker what is going on, and says when a sentence
// may be heard. Never two at once, a pause between them, nothing starts during a stroke, and a sentence whose time
// has passed is dropped. Without a key, or while the sound is off, nothing here does anything.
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
#include "sounds.h"
#include "speaker.h"
#include "wisher.h"

class Voice : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool key READ hasKey NOTIFY changed)
    Q_PROPERTY(int used READ used NOTIFY changed)
    Q_PROPERTY(int limit READ limit NOTIFY changed)
public:
    // `known` is data/voices.json.
    Voice(const QString &folder, const QUrl &service, const QVariantMap &known, QObject *parent = nullptr);
    ~Voice() override;
    void follow(Chair *chair, Wisher *wisher, Door *door, Sounds *sounds);

    bool hasKey() const { return key_; }
    int used() const { return used_; }
    int limit() const { return limit_; }
    Q_INVOKABLE void saveKey(const QString &key) { emit keyGiven(key); }
    Q_INVOKABLE void removeKey();
    Q_INVOKABLE void setLimit(int limit) { emit limitGiven(limit); }
    // The end of a visit: the look in the mirror, the way out, and Done taken back.
    Q_INVOKABLE void look() { want("mirror"); }
    Q_INVOKABLE void leave() { want("bye"); }
    Q_INVOKABLE void stay();

    // Milliseconds; the tests are in a hurry. `rest` lies between two sentences; `gap` is all that the hello, done,
    // mirror and goodbye wait; after `lull` without a stroke the visitor may say something by themselves; after
    // `patience` a kept sentence stands in for a new one that has not come.
    int rest = 10000, gap = 500, lull = 7000, patience = 3500;

signals:
    void changed();
    void wanted(const talk::Facts &facts, const QString &voice, const QString &fallback);
    void missed(const talk::Facts &facts);
    void keyGiven(const QString &key);
    void keyTaken();
    void limitGiven(int limit);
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
    };
    talk::Facts facts(const QVariantMap &visitor, const QString &moment, const QString &news, const QStringList &wishes) const;
    void fetch(const QVariantMap &visitor, const QString &moment, const QStringList &wishes, const QString &news = {});
    void ahead(const char *moment);
    void want(const QString &moment, const QString &news = {});
    void tick();
    void idle();
    void seated();
    void shown();
    void worked(const QString &tool, bool first, int strands, qreal moved);
    void stopped(const QString &tool, bool cancelled);
    void undone();
    void began();
    void forget();
    void happen(const QJsonObject &what);
    bool muted() const { return sounds_ && sounds_->muted(); }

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
};
