#include "speaker.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <algorithm>

// So many kept sentences for one moment of a visitor are variety enough: no new one is paid for.
static constexpr size_t Enough = 3;
static constexpr int Patience = 15000; // milliseconds for one request
static constexpr qint64 MostBytes = 4 << 20;

Speaker::Speaker(const QString &folder, const QUrl &service, QObject *parent)
    : QObject(parent), service_(service), key_(folder + "/key"), ledger_(folder + "/spoken.json"),
      shelf_(folder + "/sentences") {}

QUrl Speaker::service(const QString &wanted) {
    const QUrl stand(wanted, QUrl::StrictMode);
    if (stand.scheme() == "http" && stand.host() == "127.0.0.1" && stand.userInfo().isEmpty())
        return stand;
    return QUrl("https://api.minimax.io");
}

void Speaker::post(const QString &path, const QByteArray &body, std::function<void(const QByteArray &, bool reached)> then) {
    if (!net_)
        net_ = new QNetworkAccessManager(this);
    QUrl url = service_;
    url.setPath(path);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", "Bearer " + key_.read().toLatin1());
    // Nothing that tells one device from another: not its language, and no cookie that an answer leaves behind.
    request.setRawHeader("Accept-Language", "en");
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setTransferTimeout(Patience);
    // The key is not sent on to wherever an answer points.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    QNetworkReply *reply = net_->post(request, body);
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 got, qint64) {
        if (got > MostBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [reply, then = std::move(then)] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool good = reply->error() == QNetworkReply::NoError && status == 200;
        if (!good) // the number only: never what was sent or answered
            qInfo("the voice service did not answer (%d, %d)", int(reply->error()), status);
        // Without a network nothing was asked. A timeout is another matter: the service may have had the request.
        const auto e = reply->error();
        const bool reached = e != QNetworkReply::HostNotFoundError && e != QNetworkReply::ConnectionRefusedError
            && e != QNetworkReply::TemporaryNetworkFailureError && e != QNetworkReply::UnknownNetworkError;
        then(good ? reply->readAll() : QByteArray(), reached);
    });
}

void Speaker::fetch(const talk::Facts &facts, const QString &voice, const QString &fallback) {
    if (key_.read().isEmpty() || facts.wishes.isEmpty() || voice.isEmpty())
        return emit done(facts);
    std::vector<talk::Line> kept;
    for (const talk::Line &line : shelf_.lines(facts.name, facts.moment))
        // Kept by an older version, a sentence may be one that is not said any more.
        if (facts.wishes.contains(line.wish) && talk::fromTheChair(line.text, facts.moment, line.wish))
            kept.push_back(line);
    // A greeting may have a few forms. "Nearly" and "done" belong to one wish: one kept sentence will do.
    const size_t enough = facts.moment == "greet" ? Enough : 1;
    const bool paid = kept.size() < enough && ledger_.take(QDate::currentDate());
    report();
    if (!paid) {
        if (!kept.empty()) {
            const talk::Line &line = kept[QRandomGenerator::global()->bounded(quint32(kept.size()))];
            if (const auto k = shelf_.take(facts.name, facts.moment, line))
                give(facts, *k);
        }
        return emit done(facts);
    }
    post("/v1/chat/completions", talk::chatRequest(facts), [this, facts, voice, fallback](const QByteArray &body, bool reached) {
        if (!reached) {
            ledger_.giveBack(QDate::currentDate());
            report();
            return emit done(facts);
        }
        auto line = talk::chatAnswer(body, facts);
        if (!line)
            line = talk::Line{fallback, talk::ownSentence(facts.moment, fallback)};
        if (const auto k = shelf_.take(facts.name, facts.moment, *line)) { // said before: not paid for again
            give(facts, *k);
            return emit done(facts);
        }
        speak(facts, voice, *line);
    });
}

void Speaker::speak(const talk::Facts &facts, const QString &voice, const talk::Line &line) {
    if (key_.read().isEmpty()) // removed meanwhile
        return emit done(facts);
    post("/v1/t2a_v2", talk::speechRequest(line.text, voice), [this, facts, line](const QByteArray &body, bool) {
        talk::Kept kept{line, talk::speechAnswer(body)};
        if (!kept.sound.empty()) {
            shelf_.put(facts.name, facts.moment, kept);
            give(facts, kept);
        }
        emit done(facts);
    });
}

void Speaker::give(const talk::Facts &facts, const talk::Kept &kept) {
    emit ready(facts.name, facts.moment, kept.line.wish, kept.line.text, kept.sound);
}

void Speaker::saveKey(const QString &key) {
    key_.save(key);
    report();
}

void Speaker::removeKey() {
    key_.remove();
    report();
}

void Speaker::setLimit(int limit) {
    ledger_.setLimit(limit);
    report();
}

void Speaker::report() { emit stands(!key_.read().isEmpty(), ledger_.used(QDate::currentDate()), ledger_.limit()); }
