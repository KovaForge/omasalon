#pragma once
// The visitors' voices, as the window sees them: it asks the speaker for sentences ahead of time and plays one
// when a bubble comes up. Without a key, or without a network, nothing here does anything.
#include <QMap>
#include <QPointer>
#include <QSet>
#include <QThread>
#include <QVariantMap>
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

signals:
    void changed();
    void wanted(const talk::Facts &facts, const QString &voice, const QString &fallback);
    void keyGiven(const QString &key);
    void keyTaken();
    void limitGiven(int limit);

private:
    struct Ready {
        QString wish;
        std::vector<qint16> sound;
    };
    void seated();
    void shown();
    void fetch(const QVariantMap &visitor, const QString &moment, const QStringList &wishes);

    QThread thread_;
    Speaker *speaker_;
    QVariantMap known_;
    QPointer<Chair> chair_;
    QPointer<Wisher> wisher_;
    QPointer<Door> door_;
    QPointer<Sounds> sounds_;
    QMap<QString, Ready> ready_; // by visitor and moment
    QSet<QString> asked_;        // on their way
    bool key_ = false;
    int used_ = 0, limit_ = talk::DefaultLimit;
};
