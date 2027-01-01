#pragma once
// A stand-in for the voice service, on this computer only. It records what it is asked and answers in the
// service's form. Nothing leaves the computer and nothing costs anything.
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <functional>

class Standin : public QTcpServer {
public:
    struct Request { QByteArray path, authorization, language, cookie, body; };
    QList<Request> requests;
    // What the "AI" writes, given the facts it was sent. Empty: the service fails.
    std::function<QString(const QJsonObject &facts)> words = [](const QJsonObject &facts) {
        const QString wish = facts.value("wishes").toArray().at(0).toString();
        return QStringLiteral("{\"wish\": \"%1\", \"say\": \"My hair would love %2, please!\"}")
            .arg(wish, QString(wish).replace('+', " and "));
    };
    bool speechFails = false;
    int delay = 0; // milliseconds before each answer
    QByteArray redirect; // if set, every answer sends the caller elsewhere

    Standin() {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *s = nextPendingConnection()) {
                connect(s, &QTcpSocket::readyRead, this, [this, s] { read(s); });
                connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
    }
    QString url() const { return "http://127.0.0.1:" + QString::number(serverPort()); }
    int count(const char *path) const {
        int n = 0;
        for (const Request &r : requests) n += r.path == path;
        return n;
    }
    static QJsonObject facts(const Request &r) {
        const QJsonArray m = QJsonDocument::fromJson(r.body).object().value("messages").toArray();
        return QJsonDocument::fromJson(m.at(1).toObject().value("content").toString().toUtf8()).object();
    }

private:
    void read(QTcpSocket *s) {
        QByteArray all = s->property("got").toByteArray() + s->readAll();
        s->setProperty("got", all);
        const qsizetype end = all.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        qsizetype length = 0;
        Request r;
        const QList<QByteArray> head = all.left(end).split('\n');
        r.path = head.value(0).split(' ').value(1);
        for (const QByteArray &line : head) {
            const QByteArray name = line.left(line.indexOf(':')).toLower(), value = line.mid(line.indexOf(':') + 1).trimmed();
            if (name == "content-length") length = value.toLongLong();
            if (name == "authorization") r.authorization = value;
            if (name == "accept-language") r.language = value;
            if (name == "cookie") r.cookie = value;
        }
        if (all.size() < end + 4 + length)
            return;
        r.body = all.mid(end + 4, length);
        s->setProperty("got", QByteArray());
        requests << r;

        QByteArray status = "200 OK", body, more;
        if (!redirect.isEmpty()) {
            status = "307 Temporary Redirect";
            more = "Location: " + redirect + "\r\n";
        } else if (r.path == "/v1/chat/completions") {
            const QString content = words(facts(r));
            if (content.isEmpty())
                status = "500 Internal Server Error";
            else
                body = QJsonDocument(QJsonObject{{"choices", QJsonArray{QJsonObject{{"message", QJsonObject{{"content", content}}}}}}}).toJson();
        } else {
            const QByteArray sound = QByteArray(4800, '\x10'); // a tenth of a second
            body = QJsonDocument(QJsonObject{{"data", QJsonObject{{"audio", QString::fromLatin1(sound.toHex())}}},
                                             {"base_resp", QJsonObject{{"status_code", speechFails ? 1004 : 0}}}}).toJson();
        }
        QTimer::singleShot(delay, s, [=] {
        s->write("HTTP/1.1 " + status + "\r\n" + more + "Set-Cookie: who=this-device; Path=/\r\nContent-Type: application/json\r\nContent-Length: "
                 + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
        s->disconnectFromHost();
        });
    }
};
