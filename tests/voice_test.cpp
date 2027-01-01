// The visitors' voices without a window: what is sent, what may be said, the key, the daily limit, and the
// fetching, all against a stand-in service on this computer.
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "qr.h"
#include "speaker.h"
#include "standin.h"

static const char *const FakeKey = "test-key-not-real-0123456789abcdefghij";
static QStringList logged;
static void keepLog(QtMsgType, const QMessageLogContext &, const QString &m) { logged << m; }

static talk::Facts juno(const QString &moment, const QStringList &wishes) {
    return {"Juno", "female", "child", moment, wishes};
}

static QVariantMap read(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
}

class VoiceTest : public QObject {
    Q_OBJECT
private slots:
    void theRequestHoldsTheGamesFactsAndNothingElse() {
        talk::Facts f = juno("nearly", {"brush+#efcf6a"});
        f.brushed = 100;
        f.colour = 60;
        const QJsonObject body = QJsonDocument::fromJson(talk::chatRequest(f)).object();
        QCOMPARE(body.keys(), QStringList({"max_completion_tokens", "messages", "model", "thinking"}));
        QCOMPARE(body.value("model").toString(), "MiniMax-M3.1-Flash");
        QCOMPARE(body.value("thinking").toObject(), (QJsonObject{{"type", "adaptive"}}));
        const QJsonArray messages = body.value("messages").toArray();
        QCOMPARE(messages.size(), 2);
        QCOMPARE(messages[0].toObject().value("role").toString(), "system");
        QCOMPARE(messages[1].toObject().value("content").toString(),
                 "{\"hair\":{\"brushed\":100,\"colour\":60,\"curlier\":0,\"shorter\":0},\"moment\":\"nearly\","
                 "\"visitor\":{\"age\":\"child\",\"name\":\"Juno\",\"sex\":\"female\"},\"wishes\":[\"brush+yellow\"]}");
        QCOMPARE(QJsonDocument::fromJson(talk::speechRequest("Hello!", "English_PlayfulGirl")).toJson(QJsonDocument::Compact),
                 "{\"audio_setting\":{\"channel\":1,\"format\":\"pcm\",\"sample_rate\":24000},\"language_boost\":\"English\","
                 "\"model\":\"speech-2.8-turbo\",\"output_format\":\"hex\",\"stream\":false,\"text\":\"Hello!\","
                 "\"voice_setting\":{\"voice_id\":\"English_PlayfulGirl\"}}");
    }
    void onlyAKnownWishAndAShortKindSentenceAreSaid() {
        const talk::Facts f = juno("greet", {"brush", "#efcf6a"});
        auto answer = [&](const QString &content) {
            return talk::chatAnswer(QJsonDocument(QJsonObject{{"choices", QJsonArray{QJsonObject{{"message",
                QJsonObject{{"content", content}}}}}}}).toJson(), f);
        };
        auto say = [&](const QString &wish, const QString &text) {
            return answer(QJsonDocument(QJsonObject{{"wish", wish}, {"say", text}}).toJson()).has_value();
        };
        QVERIFY(say("brush", "Could you brush my hair, please?"));
        QVERIFY(say("yellow", "I would love yellow hair, like the sun!"));
        const auto thought = answer("<think>{\"wish\": \"pony\"}</think> {\"wish\": \"yellow\", \"say\": \"Yellow, please!\"}");
        QVERIFY(thought && thought->wish == "#efcf6a" && thought->text == "Yellow, please!");
        QVERIFY(!say("pony", "A pony, please!"));          // not offered
        QVERIFY(!say("blue", "Make it blue, please!"));    // not offered either
        QVERIFY(!say("yellow", "Make it blue, please!"));  // another colour than the wish
        QVERIFY(!say("brush", "one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen"));
        QVERIFY(!say("brush", "My hair is ugly, brush it."));
        QVERIFY(!say("brush", "I am not happy."));
        QVERIFY(!say("brush", "Visit www.example.com today"));
        QVERIFY(!say("brush", "Call 12345 now"));
        QVERIFY(!say("brush", ""));
        QVERIFY(!answer("I cannot help with that."));
        QVERIFY(!talk::chatAnswer("not json at all", f));
        for (const QString wish : {"brush", "shorter", "curly", "straight", "#2b2d42", "brush+#8c5a3c", "shorter+#2f8f86"})
            for (const QString moment : {"greet", "nearly", "done"})
                QVERIFY2(talk::kind(talk::ownSentence(moment, wish), wish) && talk::fromTheChair(talk::ownSentence(moment, wish), moment, wish),
                         qPrintable(talk::ownSentence(moment, wish)));
    }
    void theVisitorSpeaksAndNotTheHairdresser() {
        // Said by the real service on 1 January 2027, when the visitors sounded like the hairdresser.
        for (const QString no : {"What would you like for your hair today?", "Hello! What do you wish for your hair today?",
                                 "Hello! What would you like to do with your hair today?", "What would you like me to do with your hair?",
                                 "What would you like to do with my hair today?"})
            for (const QString wish : {"brush", "shorter"})
                QVERIFY2(!talk::fromTheChair(no, "greet", wish), qPrintable(no));
        for (const QString no : {"You are doing great, and your hair will soon be shorter!", "You are doing great with your haircut!",
                                 "Let me brush a little more!", "I'll cut a little more!"})
            QVERIFY2(!talk::fromTheChair(no, "nearly", "shorter"), qPrintable(no));
        QVERIFY(!talk::fromTheChair("Would you like a shorter cut?", "greet", "shorter"));
        QVERIFY(!talk::fromTheChair("Shall I make it short?", "greet", "shorter"));
        QVERIFY(!talk::fromTheChair("Hello! Could you brush my hair, please?", "greet", "brush+#efcf6a")); // and the yellow?
        for (const QString yes : {"Hello, could you make my hair shorter?", "Hello! Can I have a short haircut, please?", "Please trim my hair!"})
            QVERIFY2(talk::fromTheChair(yes, "greet", "shorter"), qPrintable(yes));
        QVERIFY(talk::fromTheChair("I would love curls and brown hair, please!", "greet", "curly+#8c5a3c"));
        QVERIFY(talk::fromTheChair("Keep brushing, you are doing great!", "nearly", "brush"));
        QVERIFY(talk::fromTheChair("Thank you! My hair feels so soft and smooth.", "done", "brush"));
    }
    void aKeptSentenceOfTheHairdresserIsNotSaidAgain() {
        Standin service;
        QTemporaryDir dir;
        const talk::Shelf shelf(dir.path() + "/sentences");
        for (const QString text : {"What would you like for your hair today?", "Hello! What do you wish for your hair today?",
                                   "What would you like me to do with your hair?"})
            QVERIFY(shelf.put("Juno", "greet", {{"brush", text}, {1, 2, 3}}));
        Speaker speaker(dir.path(), Speaker::service(service.url()));
        QSignalSpy ready(&speaker, &Speaker::ready), done(&speaker, &Speaker::done);
        speaker.saveKey(FakeKey);
        speaker.fetch(juno("greet", {"brush"}), "English_PlayfulGirl", "brush");
        QVERIFY(done.size() || done.wait(10000));
        QCOMPARE(ready.size(), 1);
        QCOMPARE(ready[0][3].toString(), "My hair would love brush, please!"); // a new one, although three were kept
        speaker.setLimit(0); // the day is used up: only what is kept can be said
        for (int i = 0; i < 20; i++) {
            speaker.fetch(juno("greet", {"brush"}), "English_PlayfulGirl", "brush");
            QCOMPARE(ready.last()[3].toString(), "My hair would love brush, please!");
        }
    }
    void everyVisitorHasAVoiceThatFits() {
        const QVariantMap known = read(DATA "/voices.json");
        for (const QString name : {"nell", "juno", "kofi", "ada", "sami", "ruth"}) {
            const QVariantMap v = read(QString(DATA "/visitors/") + name + ".json");
            QVERIFY2(talk::voiceFor(v, known), qPrintable(name));
            const QString sex = name == "kofi" || name == "sami" ? "male" : "female";
            QCOMPARE(v.value("voice").toMap().value("sex").toString(), sex);
        }
        const QVariantMap kofi = read(DATA "/visitors/kofi.json");
        auto with = [&](const QString &key, const QString &value) {
            QVariantMap v = kofi, voice = v.value("voice").toMap();
            voice[key] = value;
            v["voice"] = voice;
            return talk::voiceFor(v, known);
        };
        QVERIFY(!with("sex", "female"));
        QVERIFY(!with("age", "adult"));
        QVERIFY(!with("id", "English_PlayfulGirl")); // a girl's voice, whatever the file claims
        QVERIFY(!with("id", "English_Jovialman"));   // a grown man's
        QVERIFY(!with("id", "English_Nobody"));
    }
    void theKeyIsForThisUserOnlyAndCanBeRemoved() {
        QTemporaryDir dir;
        const talk::Key key(dir.path() + "/voice/key");
        QVERIFY(!key.save("too short"));
        QVERIFY(!key.save("https://example.com/a-page-that-is-long-enough-to-be-a-key"));
        QVERIFY(key.save(FakeKey));
        QCOMPARE(QFile::permissions(key.path()) & 0x0077, QFileDevice::Permissions()); // nobody else
        QCOMPARE(key.read(), FakeKey);
        QVERIFY(key.remove() && !QFile::exists(key.path()) && key.read().isEmpty());
    }
    void theCodeWithTheKeyIsRead() {
        const QImage code = QImage(DATA "/../tests/data/key-qr.png").convertToFormat(QImage::Format_Grayscale8);
        QCOMPARE(readQr(code.constBits(), code.width(), code.height(), int(code.bytesPerLine())), FakeKey);
        QImage blank(320, 240, QImage::Format_Grayscale8);
        blank.fill(255);
        QCOMPARE(readQr(blank.constBits(), 320, 240, int(blank.bytesPerLine())), "");
    }
    void theSoundIsBroughtToTheMixersRate() {
        const auto sound = talk::speechAnswer("{\"data\":{\"audio\":\"00000200\"},\"base_resp\":{\"status_code\":0}}");
        QCOMPARE(sound, (std::vector<qint16>{0, 1, 2, 2}));
        QVERIFY(talk::speechAnswer("{\"data\":{\"audio\":\"00000200\"},\"base_resp\":{\"status_code\":1004}}").empty());
        QVERIFY(talk::speechAnswer("{}").empty());
    }
    void onlyTheRealServiceOrOneOnThisComputerGetsTheKey() {
        QCOMPARE(Speaker::service("").toString(), "https://api.minimax.io");
        for (const char *no : {"http://example.com", "https://127.0.0.1.example.com", "http://127.0.0.1@example.com",
                               "http://localhost:8000", "file:///tmp/x"})
            QCOMPARE(Speaker::service(no).toString(), "https://api.minimax.io");
        QCOMPARE(Speaker::service("http://127.0.0.1:8123").toString(), "http://127.0.0.1:8123");
    }
    void sentencesAreFetchedKeptAndCounted() {
        qInstallMessageHandler(keepLog);
        Standin service;
        QTemporaryDir dir;
        Speaker speaker(dir.path(), Speaker::service(service.url()));
        QSignalSpy ready(&speaker, &Speaker::ready), done(&speaker, &Speaker::done);
        auto fetch = [&](const talk::Facts &f, const QString &fallback) {
            const qsizetype before = done.size();
            speaker.fetch(f, "English_PlayfulGirl", fallback);
            return before < done.size() || done.wait(10000);
        };
        const talk::Facts greet = juno("greet", {"brush", "#efcf6a"});
        QVERIFY(fetch(greet, "brush"));
        QCOMPARE(service.requests.size(), 0); // without a key nothing is asked

        speaker.saveKey(FakeKey);
        QVERIFY(fetch(greet, "brush"));
        QCOMPARE(ready.size(), 1);
        QCOMPARE(ready[0][2].toString(), "brush");
        QCOMPARE(service.requests.size(), 2);
        QCOMPARE(service.requests[0].path, "/v1/chat/completions");
        QCOMPARE(service.requests[0].body, talk::chatRequest(greet));
        QCOMPARE(service.requests[0].authorization, QByteArray("Bearer ") + FakeKey);
        QCOMPARE(service.requests[1].path, "/v1/t2a_v2");
        QCOMPARE(service.requests[1].body, talk::speechRequest("My hair would love brush, please!", "English_PlayfulGirl"));

        for (const auto &r : std::as_const(service.requests)) { // the stand-in has left a cookie by the second one
            QCOMPARE(r.language, "en");
            QCOMPARE(r.cookie, "");
        }

        QVERIFY(fetch(greet, "brush")); // the same words again: the sound is not paid for twice
        QCOMPARE(service.count("/v1/t2a_v2"), 1);
        QCOMPARE(ready.size(), 2);

        service.words = [](const QJsonObject &) { return QString(); }; // the writing fails: our own sentence
        QVERIFY(fetch(greet, "#efcf6a"));
        QCOMPARE(ready.last()[3].toString(), "Could you make it yellow, please?");
        service.words = [](const QJsonObject &) { return QStringLiteral("{\"wish\": \"brush\", \"say\": \"Brush, brush, please!\"}"); };
        QVERIFY(fetch(greet, "brush"));

        const qsizetype asked = service.requests.size(); // three are kept now: variety enough, nothing is paid
        QVERIFY(fetch(greet, "brush"));
        QCOMPARE(service.requests.size(), asked);
        QCOMPARE(ready.size(), 5);

        service.speechFails = true;
        const qsizetype heard = ready.size();
        QVERIFY(fetch(juno("done", {"brush"}), "brush"));
        QCOMPARE(ready.size(), heard); // no sound, no message: the bubble does the job

        speaker.setLimit(0);
        const qsizetype before = service.requests.size();
        QVERIFY(fetch(juno("nearly", {"brush"}), "brush"));
        QCOMPARE(service.requests.size(), before);

        speaker.removeKey();
        speaker.setLimit(30);
        QVERIFY(fetch(juno("nearly", {"brush"}), "brush"));
        QCOMPARE(service.requests.size(), before);
        qInstallMessageHandler(nullptr);
        for (const QString &line : std::as_const(logged))
            QVERIFY(!line.contains(FakeKey));
    }
    void anAnswerThatSendsElsewhereIsNotFollowed() {
        Standin service, other;
        service.redirect = (other.url() + "/v1/chat/completions").toLatin1();
        QTemporaryDir dir;
        Speaker speaker(dir.path(), Speaker::service(service.url()));
        QSignalSpy done(&speaker, &Speaker::done);
        speaker.saveKey(FakeKey);
        speaker.fetch(juno("greet", {"brush"}), "English_PlayfulGirl", "brush");
        QVERIFY(done.wait(10000));
        QCOMPARE(other.requests.size(), 0);
    }
    void withoutANetworkTheDaysSentencesAreNotUsedUp() {
        QTemporaryDir dir;
        Speaker speaker(dir.path(), Speaker::service("http://127.0.0.1:1")); // nobody listens there
        QSignalSpy done(&speaker, &Speaker::done), stands(&speaker, &Speaker::stands);
        speaker.saveKey(FakeKey);
        speaker.fetch(juno("greet", {"brush"}), "English_PlayfulGirl", "brush");
        QVERIFY(done.size() || done.wait(10000));
        QCOMPARE(stands.last()[1].toInt(), 0);
        QCOMPARE(talk::Ledger(dir.path() + "/spoken.json").used(QDate::currentDate()), 0);
    }
    void theDaysSentencesRunOutAndComeBack() {
        QTemporaryDir dir;
        talk::Ledger ledger(dir.path() + "/spoken.json");
        ledger.setLimit(2);
        const QDate today(2027, 1, 1);
        QVERIFY(ledger.take(today) && ledger.take(today) && !ledger.take(today));
        QCOMPARE(talk::Ledger(dir.path() + "/spoken.json").used(today), 2); // also after a restart
        QVERIFY(ledger.take(today.addDays(1)));
    }
};
QTEST_GUILESS_MAIN(VoiceTest)
#include "voice_test.moc"
