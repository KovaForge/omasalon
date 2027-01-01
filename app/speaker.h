#pragma once
// Fetches a visitor's sentence and its sound. It lives on a thread of its own, with the network, the files and
// the key, so that the window never waits. The key is read from its file for each request and goes nowhere else.
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include <memory>
#include "talk.h"

Q_DECLARE_METATYPE(talk::Facts)

class Speaker : public QObject {
    Q_OBJECT
public:
    // `folder` holds the key, the day's count and the kept sentences.
    Speaker(const QString &folder, const QUrl &service, QObject *parent = nullptr);
    // The service of MiniMax, or a stand-in on this computer. Nothing else: the key is sent there.
    static QUrl service(const QString &wanted);

public slots:
    // A new sentence of the visitor for these facts, as long as the day's limit allows, else a kept one.
    // `fallback` is the wish if the service has no answer.
    // ready() follows, or nothing: a visitor without a sentence says it with pictures.
    void fetch(const talk::Facts &facts, const QString &voice, const QString &fallback);
    // A kept sentence at once, for when the new one is late. Costs nothing.
    void recall(const talk::Facts &facts);
    void saveKey(const QString &key);
    void removeKey();
    void setLimit(int limit);
    void report(); // says how things stand

signals:
    void ready(const QString &visitor, const QString &moment, const QString &wish, const QString &text,
               const std::vector<qint16> &sound);
    void stands(bool key, int used, int limit);
    void done(const talk::Facts &facts); // the fetch has ended, with or without a sentence

private:
    void post(const QString &path, const QByteArray &body, std::function<void(const QByteArray &, bool reached)> then);
    void speak(const talk::Facts &facts, const QString &voice, const talk::Line &line);
    void give(const talk::Facts &facts, const talk::Kept &kept);
    // Gives one of the kept sentences that fits, if there is one.
    bool giveKept(const talk::Facts &facts);

    QUrl service_;
    talk::Key key_;
    talk::Ledger ledger_;
    talk::Shelf shelf_;
    QNetworkAccessManager *net_ = nullptr; // made on the speaker's own thread
};
