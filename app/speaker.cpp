#include "speaker.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QSaveFile>
#include <algorithm>

static constexpr int Patience = 15000; // milliseconds for one request
static constexpr qint64 MostBytes = 4 << 20;

Speaker::Speaker(const QString &folder, const QUrl &service, QObject *parent)
    : QObject(parent), service_(service), key_(folder + "/key"), ledger_(folder + "/spoken.json"),
      shelf_(folder + "/sentences"), switch_(folder + "/talk.json") {}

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

bool Speaker::giveKept(const talk::Facts &facts) {
    std::vector<talk::Line> fit, fresh;
    for (const talk::Line &line : shelf_.lines(facts.name, facts.shelf())) {
        // A hello names its wish, and "nearly" and "done" belong to one. The other moments go with any.
        const bool tied = facts.moment == "greet" || facts.moment == "nearly" || facts.moment == "done";
        // Kept by an older version, a sentence may be one that is not said any more.
        if ((tied && !facts.wishes.contains(line.wish)) || !talk::fits(line.text, facts, tied ? line.wish : facts.wishes.value(0)))
            continue;
        if (!facts.said.isEmpty() && facts.said.last() == line.text) // never twice in a row
            continue;
        fit.push_back(line);
        if (!facts.said.contains(line.text))
            fresh.push_back(line);
    }
    const std::vector<talk::Line> &from = fresh.empty() ? fit : fresh;
    if (from.empty())
        return false;
    const auto kept = shelf_.take(facts.name, facts.shelf(), from[QRandomGenerator::global()->bounded(quint32(from.size()))]);
    if (kept)
        give(facts, *kept);
    return kept.has_value();
}

void Speaker::recall(const talk::Facts &facts) {
    if (!key_.read().isEmpty())
        giveKept(facts);
}

void Speaker::fetch(const talk::Facts &facts, const QString &voice, const QString &fallback) {
    if (key_.read().isEmpty() || facts.wishes.isEmpty() || voice.isEmpty())
        return emit done(facts);
    if (!pay(facts.moment)) {
        giveKept(facts);
        return emit done(facts);
    }
    post("/v1/chat/completions", talk::chatRequest(facts), [this, facts, voice, fallback](const QByteArray &body, bool reached) {
        if (!reached) {
            ledger_.giveBack(QDate::currentDate());
            report();
            giveKept(facts);
            return emit done(facts);
        }
        auto line = talk::chatAnswer(body, facts);
        if (!line) { // no answer, or one that is not said: a kept one, else our own
            const QString own = talk::ownSentence(facts.moment, fallback, facts.uneven);
            if (giveKept(facts) || own.isEmpty() || facts.said.contains(own))
                return emit done(facts);
            line = talk::Line{fallback, own};
        }
        if (const auto k = shelf_.take(facts.name, facts.shelf(), *line)) { // said before: not paid for again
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
            shelf_.put(facts.name, facts.shelf(), kept);
            give(facts, kept);
        } else {
            giveKept(facts);
        }
        emit done(facts);
    });
}

void Speaker::give(const talk::Facts &facts, const talk::Kept &kept) {
    emit ready(facts.name, facts.shelf(), kept.line.wish, kept.line.text, kept.sound);
}

void Speaker::saveKey(const QString &key) {
    key_.save(key);
    report();
}

void Speaker::removeKey() {
    key_.remove();
    QFile::remove(switch_);
    report();
}

void Speaker::setLimit(int limit) {
    ledger_.setLimit(limit);
    report();
}

void Speaker::report() {
    const bool key = !key_.read().isEmpty();
    emit stands(key, ledger_.used(QDate::currentDate()), ledger_.limit(), key && talking());
}

bool Speaker::pay(const QString &moment) {
    const QDate today = QDate::currentDate();
    const bool paid = (ledger_.left(today) >= talk::Reserve || talk::comesFirst(moment)) && ledger_.take(today);
    report();
    return paid;
}

bool Speaker::talking() const {
    QFile f(switch_);
    return f.open(QIODevice::ReadOnly) && QJsonDocument::fromJson(f.read(256)).object().value("on").toBool();
}

void Speaker::setTalking(bool on) {
    if (on && !key_.read().isEmpty()) {
        QDir().mkpath(QFileInfo(switch_).absolutePath());
        QSaveFile f(switch_);
        if (f.open(QIODevice::WriteOnly)) {
            f.write("{\"on\":true}\n");
            f.commit();
        }
    } else {
        QFile::remove(switch_);
    }
    report();
}

void Speaker::answer(int id, const talk::Facts &facts, const QString &voice) {
    const auto none = [this, id] { emit answered(id, {}, {}, {}); };
    if (id <= dropped_ || key_.read().isEmpty() || facts.wishes.isEmpty() || voice.isEmpty() || !pay(facts.moment))
        return none();
    post("/v1/chat/completions", talk::chatRequest(facts), [this, id, facts, voice, none](const QByteArray &body, bool reached) {
        if (!reached) {
            ledger_.giveBack(QDate::currentDate());
            report();
            return none();
        }
        const auto line = talk::chatAnswer(body, facts);
        if (!line || id <= dropped_ || key_.read().isEmpty())
            return none();
        post("/v1/t2a_v2", talk::speechRequest(line->text, voice), [this, id, line](const QByteArray &sound, bool) {
            emit answered(id, line->wish, line->text, talk::speechAnswer(sound));
        });
    });
}

void Speaker::phrase(int which, const QString &visitor, const QString &voice) {
    const talk::Line line{{}, talk::fixedSentence(talk::Fixed(which))};
    const QString shelf = "fixed-" + QString::number(which);
    if (const auto kept = shelf_.take(visitor, shelf, line))
        return emit phrased(which, visitor, kept->sound);
    if (key_.read().isEmpty() || voice.isEmpty() || !pay("answer"))
        return emit phrased(which, visitor, {});
    post("/v1/t2a_v2", talk::speechRequest(line.text, voice), [this, which, visitor, shelf, line](const QByteArray &body, bool reached) {
        const talk::Kept kept{line, talk::speechAnswer(body)};
        if (!kept.sound.empty())
            shelf_.put(visitor, shelf, kept);
        else if (!reached) {
            ledger_.giveBack(QDate::currentDate());
            report();
        }
        emit phrased(which, visitor, kept.sound);
    });
}
