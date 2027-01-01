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
    // Whether the child may talk to the visitors. Off until a grown-up switches it on, and off again without a key.
    void setTalking(bool on);
    void report(); // says how things stand
    // An answer to what the hairdresser said. It is never kept: it can repeat the child's words. answered() follows,
    // with no sound if there is none to be had.
    void answer(int id, const talk::Facts &facts, const QString &voice);
    // Nobody waits for the answers up to this one any more: no sound is paid for.
    void drop(int id) { dropped_ = id; }
    // One of the fixed sentences in a visitor's voice: spoken once, then kept. phrased() follows.
    void phrase(int which, const QString &visitor, const QString &voice);

signals:
    void ready(const QString &visitor, const QString &moment, const QString &wish, const QString &text,
               const std::vector<qint16> &sound);
    void stands(bool key, int used, int limit, bool talking);
    void answered(int id, const QString &wish, const QString &text, const std::vector<qint16> &sound);
    void phrased(int which, const QString &visitor, const std::vector<qint16> &sound);
    void done(const talk::Facts &facts); // the fetch has ended, with or without a sentence

private:
    void post(const QString &path, const QByteArray &body, std::function<void(const QByteArray &, bool reached)> then);
    void speak(const talk::Facts &facts, const QString &voice, const talk::Line &line);
    void give(const talk::Facts &facts, const talk::Kept &kept);
    bool pay(const QString &moment); // counts one sentence, if the day still has one for this moment
    bool talking() const;
    // Gives one of the kept sentences that fits, if there is one.
    bool giveKept(const talk::Facts &facts);

    QUrl service_;
    talk::Key key_;
    talk::Ledger ledger_;
    talk::Shelf shelf_;
    QString switch_; // the file that says whether talking is on
    int dropped_ = 0;
    QNetworkAccessManager *net_ = nullptr; // made on the speaker's own thread
};
