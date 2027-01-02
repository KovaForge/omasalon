// The real window with its tool tiles: a second finger on a tile during a stroke changes nothing.
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "chair.h"
#include "door.h"
#include "looks.h"
#include "pace.h"
#include "scanner.h"
#include "shape.h"
#include "standin.h"
#include "voice.h"
#include "sounds.h"
#include "wisher.h"

class WindowTest : public QObject {
    Q_OBJECT
    QPointingDevice *screen = QTest::createTouchDevice();
    QScopedPointer<QQmlApplicationEngine> engine;
    QQuickWindow *w = nullptr;
    Chair *chair = nullptr;
    QVariantList stations;
    QScopedPointer<Sounds> sounds;
    QScopedPointer<Door> door;
    QString phase() const { return w->property("phase").toString(); }
    QString name() const { return chair->character().value("name").toString().toLower(); }
    void tap(const char *what) {
        QTest::touchEvent(w, screen).press(1, tile(what));
        QTest::touchEvent(w, screen).release(1, tile(what));
    }
    // The Done tile as it is on the screen.
    bool doneShown() const {
        QList<QQuickItem *> todo{w->contentItem()};
        while (!todo.isEmpty()) {
            QQuickItem *item = todo.takeLast();
            if (item->property("modelData").toMap().value("do") == "done")
                return item->isVisible();
            todo += item->childItems();
        }
        return false;
    }
    int lying() const {
        int n = 0;
        for (const salon_Piece &p : chair->core().state().piece) n += p.state != 0;
        return n;
    }
    Wisher *wisher() const { return w->property("wisher").value<Wisher *>(); }
    // Taps all over the hair with the tool in hand, until the bubble shows `what` or there is nothing more to do.
    bool tapsUntil(const QString &what) {
        for (int round = 0; round < 60; round++)
            for (int y = -170; y <= 250; y += 60)
                for (int x = -200; x <= 200; x += 50) {
                    chair->press(QPointF(x, y));
                    chair->release(false);
                    if (wisher()->showing() == what)
                        return true;
                }
        return false;
    }
    bool tapsBrushUntilDone() {
        chair->setProperty("tool", "brush");
        return tapsUntil("done");
    }
    void picture(const char *name) { // for a look at the bubbles: SALON_SHOTS=folder
        const QString folder = qEnvironmentVariable("SALON_SHOTS");
        if (folder.isEmpty())
            return;
        QTest::qWait(700);
        QVERIFY(w->grabWindow().save(folder + "/" + name + ".png"));
    }
    static int megabytes() {
        QFile f("/proc/self/status");
        if (f.open(QIODevice::ReadOnly))
            for (const QByteArray &l : f.readAll().split('\n'))
                if (l.startsWith("VmRSS:"))
                    return l.mid(6).simplified().split(' ').first().toInt() / 1024;
        return 0;
    }

    static QVariantMap read(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
    }
    // The middle of a tile, in window points. At 1080 x 810 the stage is not scaled.
    QPoint tile(const QString &what) const {
        for (const QVariant &v : stations) {
            const QVariantMap m = v.toMap();
            if (m.value("do") == what)
                return QPoint(m.value("x").toInt(), m.value("y").toInt()) + QPoint(1, 1) * (m.value("size").toInt() / 2);
        }
        return {};
    }
    float total() const {
        float t = 0;
        for (unsigned i = 0; i < chair->core().state().strands; i++) t += chair->core().state().look.length[i];
        return t;
    }
    // A stand-in that writes a new sentence for every moment, and a visitor who is in no hurry to speak again.
    struct Visit {
        Standin service;
        QTemporaryDir dir;
        std::unique_ptr<Voice> voice;
        QStringList moments, texts;
        QList<qint64> at;
        QElapsedTimer clock;
        int n = 0;
    };
    void visit(Visit &v) {
        v.service.words = [&v](const QJsonObject &facts) {
            const QString wish = facts.value("wishes").toArray().at(0).toString(), moment = facts.value("moment").toString();
            const QString count(++v.n, 'o');
            const QString say = moment == "greet" ? "So" + count + ", " + QString(wish).replace('+', " and ") + " please!"
                : moment == "ask" ? "Would curls suit me, so" + count + "?" : "So" + count + " lovely!";
            return QString::fromUtf8(QJsonDocument(QJsonObject{{"wish", wish}, {"say", say}}).toJson());
        };
        talk::Key(v.dir.path() + "/key").save("test-key-not-real-0123456789abcdefghij");
        talk::Ledger(v.dir.path() + "/spoken.json").setLimit(200);
        v.voice = std::make_unique<Voice>(v.dir.path(), Speaker::service(v.service.url()), read(QStringLiteral(DATA "/voices.json")));
        v.voice->rest = 600;
        v.voice->gap = 100;
        v.voice->lull = 900;
        v.voice->patience = 2000;
        v.clock.start();
        connect(v.voice.get(), &Voice::spoke, this, [&v](const QString &, const QString &moment, const QString &text) {
            v.moments << moment;
            v.texts << text;
            v.at << v.clock.elapsed();
        });
        v.voice->follow(chair, wisher(), door.data(), sounds.data());
        w->setProperty("voice", QVariant::fromValue<QObject *>(v.voice.get()));
    }
    static QStringList logged;
    static void keepLog(QtMsgType, const QMessageLogContext &, const QString &m) { logged << m; }
    static void put(const QString &file, const QByteArray &bytes) {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
    }
    static QByteArray get(const QString &file) {
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    // A stand-in for the speech helper: it "hears" what is in the file `said`, and notes what it is told.
    static QString standInEar(const QString &folder) {
        const QString path = folder + "/ear.sh";
        put(path, "#!/bin/sh\nd=${0%/*}\necho start >> \"$d/log\"\nwhile [ -e \"$d/slow\" ]; do sleep 0.05; done\necho ready\n"
                  "while read -r c; do\n  echo \"$c\" >> \"$d/log\"\n  case $c in\n    hold) echo listening; echo 'level 5' ;;\n"
                  "    tap|stop) if [ -s \"$d/said\" ]; then echo \"text $(cat \"$d/said\")\"; else echo nothing; fi ;;\n"
                  "  esac\ndone\n");
        QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        return path;
    }
    // A visit with talking, and its stand-ins: the voice service answers "pink" to what is said.
    void talkingVisit(Visit &v, bool on = true) {
        if (on)
            put(v.dir.path() + "/talk.json", "{\"on\":true}");
        visit(v);
        const auto usual = v.service.words;
        v.service.words = [usual](const QJsonObject &facts) {
            if (facts.value("moment").toString() != "answer")
                return usual(facts);
            const QJsonArray wishes = facts.value("wishes").toArray();
            const QString wish = wishes.last().toString();
            return QString::fromUtf8(QJsonDocument(QJsonObject{{"wish", wish}, {"say", "Yes please, that sounds lovely!"}}).toJson());
        };
        v.voice->think = 20000;
        v.voice->giveUp = 20000;
        v.voice->hearing(standInEar(v.dir.path()), DATA "/words.txt");
        v.voice->ear()->temperature = [] { return 40; };
    }
    static int answers(const Standin &service) {
        int n = 0;
        for (const auto &r : std::as_const(service.requests))
            n += r.path == "/v1/chat/completions" && Standin::facts(r).value("moment").toString() == "answer";
        return n;
    }
    QPoint talkButton() const { return {968, 724}; }
    // Held for longer than a tap.
    void say(Visit &v, const char *what) {
        put(v.dir.path() + "/said", what);
        QTest::touchEvent(w, screen).press(5, talkButton());
        QTRY_COMPARE(v.voice->mic(), "listening");
        QTest::qWait(500);
        QTest::touchEvent(w, screen).release(5, talkButton());
    }

    // One stroke with a tool, on the hair.
    void work(const char *tool, const QString &colour = {}) {
        chair->setProperty("tool", tool);
        if (!colour.isEmpty())
            chair->setProperty("colour", QColor(colour));
        chair->press(QPointF(-150, -60));
        chair->drag(QPointF(150, -90));
        chair->release(false);
    }
private slots:
    // The key scanner's picture on the iPad, in all four positions. Both of its cameras say 270. A camera picture with a
    // red top left and a blue top right corner is drawn, and the corners are looked for on the screen.
    void theScannersPictureStandsUprightInEveryPosition() {
        QImage seen(160, 90, QImage::Format_RGB32);
        seen.fill(Qt::gray);
        {
            QPainter p(&seen);
            p.fillRect(0, 0, 30, 30, Qt::red);
            p.fillRect(130, 0, 30, 30, Qt::blue);
        }
        // Clockwise turns, for the screen turned by 0, 90, 180 and 270.
        const struct { CameraMount camera; int turn[4]; bool mirrored; } cameras[] = {
            {{CameraMount::Front, 270}, {90, 0, 270, 180}, true},
            {{CameraMount::Back, 270}, {90, 180, 270, 0}, false},
            {{CameraMount::Unknown, 0}, {0, 0, 0, 0}, true}};
        for (const auto &c : cameras)
            for (int i = 0; i < 4; i++) {
                QImage screenful(200, 200, QImage::Format_RGB32);
                screenful.fill(Qt::black);
                QPainter p(&screenful);
                drawCamera(&p, screenful.size(), seen, c.camera, i * 90);
                p.end();
                // Where the corners should be: turn the picture, then mirror it.
                QImage wanted = seen.transformed(QTransform().rotate(c.turn[i]));
                if (c.mirrored)
                    wanted = wanted.mirrored(true, false);
                wanted = wanted.scaled(200, 200, Qt::KeepAspectRatio);
                const QPoint at((200 - wanted.width()) / 2, (200 - wanted.height()) / 2);
                for (int y = 6; y < wanted.height(); y += 12)
                    for (int x = 6; x < wanted.width(); x += 12) {
                        const QColor a = screenful.pixelColor(at + QPoint(x, y)), b = wanted.pixelColor(x, y);
                        if (b == QColor(Qt::red) || b == QColor(Qt::blue) || b == QColor(Qt::gray))
                            QVERIFY2(a == b, qPrintable(QStringLiteral("camera %1, screen %2, at %3,%4: %5 not %6")
                                     .arg(c.camera.facing).arg(i * 90).arg(x).arg(y).arg(a.name(), b.name())));
                    }
            }
    }
    void init() {
        const QDir data(DATA);
        const QString look = data.absoluteFilePath("looks/workshop"), who = data.absoluteFilePath("visitors/juno");
        const QVariantMap l = read(look + "/look.json");
        QVariantMap person = read(who + ".json");
        person["hair"] = read(who + "/hair3d.json");
        stations = l.value("layouts").toMap().value("landscape").toMap().value("stations").toList();
        sounds.reset(new Sounds(data.absoluteFilePath("sounds"))); // never opened: nothing is heard
        door.reset(new Door(data.absolutePath(), "juno", QString())); // turns go on, nothing is saved
        engine.reset(new QQmlApplicationEngine);
        engine->setInitialProperties({{"look", l}, {"visitor", person},
            {"lookFolder", QUrl::fromLocalFile(look)}, {"visitorFolder", QUrl::fromLocalFile(who)},
            {"sounds", QVariant::fromValue<QObject *>(sounds.data())}, {"door", QVariant::fromValue<QObject *>(door.data())}});
        engine->loadFromModule("OmaSalon", "Main");
        QVERIFY(!engine->rootObjects().isEmpty());
        w = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        w->resize(1080, 810);
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w));
        chair = w->property("chair").value<Chair *>();
        sounds->follow(chair);
    }
    void cleanup() { engine.reset(); }

    void nothingIsTimedUnlessAsked() {
        QVERIFY(!chair->timed());
        QVERIFY(!w->findChild<TouchLog *>());
    }
    // Waits until the picture after what has just been done is on the screen.
    bool pictured() {
        QSignalSpy swapped(w, &QQuickWindow::frameSwapped);
        w->update();
        return swapped.wait(5000) && (w->update(), swapped.wait(5000));
    }
    void aTouchIsTimedToThePictureThatShowsIt() {
        chair->timeTouches(w);
        TouchLog *log = chair->timed();
        chair->setProperty("tool", "cut");
        const QPoint from(470, 320), to(600, 320);
        QTest::touchEvent(w, screen).press(1, from);
        QVERIFY(pictured());
        QTest::touchEvent(w, screen).move(1, to);
        QVERIFY(pictured());
        QTest::touchEvent(w, screen).release(1, to);
        QVERIFY(pictured());
        const QString line = log->line();
        QVERIFY2(line.startsWith("touch: 3 reactions, "), qPrintable(line));
        tap("colour"); // a tile
        QVERIFY(pictured());
        QCOMPARE(chair->tool(), "colour");
        const QString tile = log->line();
        QVERIFY2(tile.startsWith("touch: 1 reactions, "), qPrintable(tile));
    }
    void touchesThatChangeNothingAreNotCounted() {
        chair->timeTouches(w);
        TouchLog *log = chair->timed();
        chair->setProperty("tool", "cut");
        QVERIFY(pictured());
        tap("cut"); // the tool already in hand
        QVERIFY(pictured());
        QTest::touchEvent(w, screen).press(1, QPoint(900, 40)); // beside the head: nothing turns without a drag
        QTest::touchEvent(w, screen).release(1, QPoint(900, 40));
        QVERIFY(pictured());
        QCOMPARE(log->line(), QString());
        // A second finger while one works, and a palm that lifts together with it.
        QTest::touchEvent(w, screen).press(1, QPoint(470, 320));
        QVERIFY(pictured());
        QTest::touchEvent(w, screen).stationary(1).press(2, QPoint(390, 300));
        QTest::touchEvent(w, screen).stationary(1).move(2, QPoint(600, 320));
        QVERIFY(pictured());
        QTest::touchEvent(w, screen).release(1, QPoint(470, 320)).release(2, QPoint(600, 320));
        QVERIFY(pictured());
        const QString line = log->line();
        QVERIFY2(line.startsWith("touch: 2 reactions, "), qPrintable(line)); // the first finger, down and up
    }
    // A tap that does nothing on a screen at rest must not be timed with what comes later. No picture is drawn
    // between the tap and what follows it here, as on a screen at rest.
    void anOldTapIsNotTimedWithALaterChange() {
        chair->timeTouches(w);
        TouchLog *log = chair->timed();
        chair->setProperty("tool", "cut");
        QVERIFY(pictured());
        const QPoint beside(900, 40), head(470, 320);
        auto tapBeside = [&] {
            QTest::touchEvent(w, screen).press(1, beside);
            QTest::touchEvent(w, screen).release(1, beside);
        };
        tapBeside();
        QCoreApplication::sendPostedEvents(log); // the event loop's next turn
        chair->setProperty("tool", "colour"); // a change of the game's own, no finger
        QVERIFY(pictured());
        QCOMPARE(log->line(), QString());
        tapBeside();
        QTest::qSleep(700);
        QTest::touchEvent(w, screen).press(1, head); // the same finger number again
        QVERIFY(pictured());
        const QString line = log->line();
        QVERIFY2(line.startsWith("touch: 1 reactions, "), qPrintable(line));
        QVERIFY2(line.section("worst ", 1).section(' ', 0, 0).toDouble() < 600, qPrintable(line));
        QTest::touchEvent(w, screen).release(1, head);
    }
    void aTileTappedWhenNothingHappensWorks() {
        QTest::touchEvent(w, screen).press(1, tile("colour"));
        QTest::touchEvent(w, screen).release(1, tile("colour"));
        QCOMPARE(chair->tool(), "colour");
    }
    // The names of what is playing, and "name~" for a loop.
    QStringList heard() {
        QStringList out;
        for (const auto &p : sounds->mixer().playing())
            out << QString::fromStdString(p.name) + (p.looping ? "~" : "");
        return out;
    }
    void stroke(const char *tool, QPoint from, QPoint to) {
        chair->setProperty("tool", tool);
        sounds->mixer().stopAll();
        QTest::touchEvent(w, screen).press(1, from).commit();
        QTest::touchEvent(w, screen).move(1, to);
        QTest::qWait(100);
    }
    void lift(QPoint at) { QTest::touchEvent(w, screen).release(1, at); }

    void everyToolHasItsOwnSound() {
        const QPoint a(470, 320), b(600, 320), top(330, 130), along(470, 130);
        stroke("cut", a, b);
        QVERIFY(heard().contains("snip"));
        lift(b);
        stroke("colour", top, along);
        QVERIFY(heard().contains("dab"));
        lift(along);
        stroke("curl", top, along);
        QVERIFY(heard().contains("curler-clip"));
        lift(along);
        QVERIFY(heard().contains("curler-spring"));
        stroke("straighten", top, along);
        QVERIFY(heard().contains("straightener-click"));
        QVERIFY(heard().contains("straightener-glide~"));
        lift(along);
        QVERIFY(!heard().contains("straightener-glide~"));
        stroke("grow", a, b);
        QVERIFY(heard().contains("potion-cork"));
        QTRY_VERIFY(heard().contains("potion-shimmer~")); // the press is on the face: the move reaches the hair
        lift(b);
        QVERIFY(!heard().contains("potion-shimmer~"));
        sounds->mixer().stopAll();
        QTest::touchEvent(w, screen).press(1, tile("undo"));
        QTest::touchEvent(w, screen).release(1, tile("undo"));
        QTRY_VERIFY(heard().contains("undo"));
    }
    void theSoundTileTurnsEverythingOff() {
        QTest::touchEvent(w, screen).press(1, tile("sound"));
        QTest::touchEvent(w, screen).release(1, tile("sound"));
        QTRY_VERIFY(sounds->muted());
        const float before = total();
        stroke("cut", QPoint(470, 320), QPoint(600, 320));
        lift(QPoint(600, 320));
        QVERIFY(heard().isEmpty());
        QVERIFY(total() < before); // and the game goes on
        QTest::touchEvent(w, screen).press(1, tile("sound"));
        QTest::touchEvent(w, screen).release(1, tile("sound"));
        QTRY_VERIFY(!sounds->muted());
    }
    void aPalmOnAToolDuringACutChangesNothing() {
        const float before = total();
        QTest::touchEvent(w, screen).press(1, QPoint(470, 320));
        QTest::touchEvent(w, screen).move(1, QPoint(560, 320));
        QTRY_VERIFY(total() < before); // the move comes with the next picture, which a slow machine is late with
        const float cut = total();
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("curl"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("curl"));
        QVERIFY(chair->busy());
        QCOMPARE(chair->tool(), "cut");
        QVERIFY(total() <= cut);
        QTest::touchEvent(w, screen).release(1, QPoint(560, 320));
        QVERIFY(total() <= cut); // nothing came back; hair that swings into the resting scissors is cut too
    }
    void everyVisitorWithHairLoads() {
        for (const QString name : {"nell", "juno", "kofi", "ada", "sami", "ruth"}) {
            auto read = [&](const QString &path) {
                QFile f(QStringLiteral(DATA "/visitors/") + path);
                return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
            };
            QVariantMap who = read(name + ".json");
            who["hair"] = read(name + "/hair3d.json");
            Chair other;
            other.setCharacter(who);
            QCOMPARE(other.character().value("name"), who.value("name"));
            QVERIFY(other.core().state().strands > 0);
            QCOMPARE(other.core().crashes(), 0);
        }
    }
    void aPalmOnUndoDuringACutChangesNothing() {
        QTest::touchEvent(w, screen).press(1, QPoint(470, 320)).commit();
        QTest::touchEvent(w, screen).release(1, QPoint(560, 320));
        const float first = total();
        QTest::touchEvent(w, screen).press(1, QPoint(300, 340));
        QTest::touchEvent(w, screen).move(1, QPoint(230, 340));
        QTRY_VERIFY(total() < first);
        const float second = total();
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("undo"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("undo"));
        QVERIFY(chair->busy());
        QVERIFY(total() <= second); // nothing came back; on a slow machine hair swings into the resting scissors
        QTest::touchEvent(w, screen).release(1, QPoint(230, 340));
        QVERIFY(total() <= second);
        chair->undo();
        QCOMPARE(total(), first);
    }
    // Lengths and colours of the seated visitor's hair.
    QByteArray look() const {
        const salon_State &s = chair->core().state();
        QByteArray out(reinterpret_cast<const char *>(s.look.length), s.strands * sizeof s.look.length[0]);
        return out.append(reinterpret_cast<const char *>(s.look.style), s.strands * 16 * sizeof s.look.style[0]);
    }
    // The game is closed and opened again, and Juno is in the chair.
    void again(Looks &looks) {
        cleanup();
        init();
        chair->keep(&looks);
    }
    void theyComeBackAsTheyLeft() {
        QTemporaryDir kept;
        Looks looks(kept.path());
        const QString file = kept.filePath("juno");
        chair->keep(&looks);
        const QByteArray first = look();
        QVERIFY(!chair->altered());
        picture("returning-first");
        work("cut");
        work("colour", "#2f8f86");
        const QByteArray made = look();
        QVERIFY(made != first);
        // A finger that is still down is not kept: only the last finished stroke.
        chair->setProperty("tool", "cut");
        chair->press(QPointF(-150, 40));
        chair->drag(QPointF(150, 40));
        QVERIFY(look() != made);
        looks.wait();
        QVERIFY(QFile::exists(file));
        again(looks);
        QCOMPARE(look(), made);
        QVERIFY(chair->altered() && !chair->canUndo());
        picture("returning-after-reopen");
        w->resize(810, 1080);
        picture("returning-upright");
        w->resize(1080, 810);
        QTRY_COMPARE(w->width(), 1080);
        QTest::qWait(200);

        // Round the whole salon and back.
        w->setProperty("pace", 0.02);
        for (int i = 0; i < 6; i++) {
            QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
            tap("done");
            QTRY_COMPARE(phase(), "goodbye");
        }
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        QCOMPARE(name(), "juno");
        QCOMPARE(look(), made);

        // A fresh start by its tile: the first hairstyle, and no file. Undo takes it back.
        tap("fresh");
        QTRY_COMPARE(look(), first);
        QVERIFY(!chair->altered());
        looks.wait();
        QVERIFY(!QFile::exists(file));
        chair->undo();
        QCOMPARE(look(), made);
        looks.wait();
        QVERIFY(QFile::exists(file));

        // A damaged file is the first hairstyle, and the game goes on.
        const QByteArray good = get(file);
        for (const QByteArray &bad : {QByteArray("nonsense"), good.left(good.size() / 2), good.left(good.indexOf('\n', 13) + 1) + "\x7f\xff\xff\xffx"}) {
            put(file, bad);
            again(looks);
            QCOMPARE(look(), first);
            QCOMPARE(chair->core().crashes(), 0);
        }
    }
    // Who comes back brushed is not asked to be brushed.
    void aWishThatIsAlreadyTrueIsNotMade() {
        QTemporaryDir kept;
        Looks looks(kept.path());
        chair->keep(&looks);
        QVERIFY(wisher()->offers().contains("brush"));
        QVERIFY(wisher()->ask("brush"));
        QVERIFY(tapsBrushUntilDone());
        again(looks);
        QVERIFY(!wisher()->offers().contains("brush"));
        QVERIFY(!wisher()->offers().isEmpty());
    }

    void doneSeatsTheNextVisitorWithNothingLeftOver() {
        w->setProperty("pace", 1); // slow enough to see every part, also on a slow machine
        stroke("cut", QPoint(470, 320), QPoint(600, 320));
        lift(QPoint(600, 320));
        QVERIFY(chair->canUndo());
        QVERIFY(lying() > 0);
        QVERIFY(doneShown());
        tap("done");
        QTRY_COMPARE(phase(), "goodbye");
        QVERIFY(!doneShown());
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "coming", 30000);
        QVERIFY(!doneShown());
        QCOMPARE(name(), "nell"); // juno was here
        QVERIFY(heard().contains("bell"));
        QTRY_VERIFY(heard().contains("step"));
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        QVERIFY(doneShown());
        QVERIFY(!chair->canUndo());
        QCOMPARE(lying(), 0);
        stroke("cut", QPoint(200, 130), QPoint(590, 130)); // and the chair works as before, here on two puffs
        qWarning() << "busy" << chair->busy() << total() << chair->tool() << chair->at() << lying();
        lift(QPoint(600, 320));
        QVERIFY(chair->canUndo());
    }
    void aTurnedVisitorLooksInTheMirrorAndLeavesTheCutHair() {
        QObject *visitor = w->findChild<QObject *>("visitor"), *cut = w->findChild<QObject *>("cut-hair");
        QVERIFY(visitor && cut);
        stroke("cut", QPoint(470, 320), QPoint(600, 320));
        lift(QPoint(600, 320));
        QVERIFY(lying() > 0);
        chair->setYaw(150);
        tap("done");
        QTRY_COMPARE(phase(), "goodbye");
        QTRY_VERIFY_WITH_TIMEOUT(w->property("delighted").toBool(), 10000);
        QCOMPARE(chair->yaw(), 0.0); // the face, not the back of the head
        QTRY_VERIFY_WITH_TIMEOUT(w->property("gone").toDouble() > 0.1, 10000);
        QVERIFY(visitor->property("x").toDouble() < -50);
        QCOMPARE(cut->property("x").toDouble(), 0.0);
        QVERIFY(lying() > 0);
    }
    void aDamagedMeshIsRefused() {
        QFile good(DATA "/models/juno/head.mesh");
        QVERIFY(good.open(QIODevice::ReadOnly));
        const QByteArray all = good.readAll();
        quint32 vertices = 0;
        std::memcpy(&vertices, all.constData() + 4, 4);
        QByteArray wrong = all;
        const quint32 none = vertices; // one past the last corner
        std::memcpy(wrong.data() + 40 + vertices * 40 + 12, &none, 4);
        QTemporaryDir dir;
        int n = 0;
        for (const QByteArray &bytes : {all, all.left(all.size() / 2), wrong}) {
            QFile f(dir.filePath(QString::number(n)));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(bytes);
            f.close();
            if (n)
                QTest::ignoreMessage(QtWarningMsg, QRegularExpression("^not a mesh: "));
            Shape shape;
            shape.setSource(QUrl::fromLocalFile(f.fileName()));
            QCOMPARE(shape.vertexData().isEmpty(), n++ > 0);
        }
    }
    void undoDuringTheGoodbyeBringsThemBack() {
        stroke("cut", QPoint(470, 320), QPoint(600, 320));
        lift(QPoint(600, 320));
        const float cut = total();
        w->setProperty("pace", 3); // time to tap, also on a slow machine
        for (const double out : {0.0, 0.1}) { // at the mirror, and on the way out
            tap("done");
            QTRY_COMPARE(phase(), "goodbye");
            QTest::qWait(300);
            QTRY_VERIFY_WITH_TIMEOUT(w->property("gone").toDouble() >= out, 30000);
            tap("cut"); // the other tiles rest
            tap("done");
            QCOMPARE(phase(), "goodbye");
            tap("undo");
            tap("undo"); // an eager second tap takes nothing of the haircut back
            QTRY_COMPARE(phase(), "here");
            QCOMPARE(total(), cut);
            QTRY_VERIFY(chair->seated());
            QCOMPARE(w->property("gone").toDouble(), 0);
        }
        QTest::qWait(10000); // nothing of the goodbye is left running
        QCOMPARE(name(), "juno");
        QCOMPARE(total(), cut); // the way back takes no haircut back
        tap("undo");
        QTRY_VERIFY(total() > cut);
    }
    void aRestingHandDoesNotPressDone() {
        QTest::touchEvent(w, screen).press(1, tile("done"));
        QTest::qWait(1500);
        QTest::touchEvent(w, screen).release(1, tile("done"));
        QTest::qWait(100);
        QCOMPARE(phase(), "here");
    }
    void aFingerThatStaysDownDoesNothingToTheNextVisitor() {
        w->setProperty("pace", 1);
        chair->setProperty("tool", "cut");
        QTest::touchEvent(w, screen).press(1, QPoint(470, 320));
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("done"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("done"));
        QCOMPARE(phase(), "here"); // not while a tool is in use
        QTest::touchEvent(w, screen).release(1, QPoint(470, 320));
        tap("done");
        QTRY_COMPARE(phase(), "goodbye");
        QTest::touchEvent(w, screen).press(3, QPoint(470, 320)); // lands during the goodbye and stays
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        const float fresh = total();
        QTest::touchEvent(w, screen).move(3, QPoint(600, 320));
        QVERIFY(!chair->busy());
        QCOMPARE(total(), fresh);
        QTest::touchEvent(w, screen).release(3, QPoint(600, 320));
        QVERIFY(!chair->canUndo());
        // Even a stroke that is going on when the chair is left ends there.
        QTest::touchEvent(w, screen).press(4, QPoint(470, 320));
        QVERIFY(chair->busy());
        chair->setSeated(false);
        QVERIFY(!chair->busy());
        chair->setSeated(true);
        QTest::touchEvent(w, screen).release(4, QPoint(470, 320));
    }
    // An even cut passes, the same on one side only does not, nor does a lock that was left, and what a child of
    // four cannot avoid does: for all six visitors.
    void onlyAnEvenCutIsJustRight() {
        const auto cut = [](Chair &c, float x0, float y0, float x1, float y1) {
            Core &core = const_cast<Core &>(c.core()); // the scissors in front of the face, without a window
            const auto at = [](float x, float y) { return salon_Reach{{0, 0, 2000}, {x, y, 0}, {x, y, 0}, 9}; };
            QCOMPARE(core.begin(), Core::Ok);
            const int n = std::max(1, int(std::abs(x1 - x0) / 12));
            for (int i = 0; i < n; i++) {
                salon_Reach r = at(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n);
                r.to = at(x0 + (x1 - x0) * (i + 1) / n, y0 + (y1 - y0) * (i + 1) / n).to;
                core.apply(Core::Cut, r, 1, 0);
            }
            core.end();
        };
        const auto verdict = [](const Chair &c) {
            salon_Verdict v{};
            c.core().judge({{2, 0}}, v);
            return v;
        };
        for (const QString &who : {"juno", "nell", "sami", "ada", "ruth", "kofi"}) {
            const QVariantMap visitor = door->visitor(who).value("visitor").toMap();
            Chair c;
            const auto sit = [&] {
                c.setCharacter({});
                c.setCharacter(visitor);
            };
            const QByteArray name = who.toUtf8();
            sit();
            QVERIFY2(verdict(c).place == 0, name); // a style that starts uneven is not blamed
            if (who == "ada") { // her hair is long: one stroke this high is not yet 15 percent of it
                for (float y : {90.f, 60.f, 30.f, 0.f, -40.f})
                    cut(c, -220, y, 220, y);
            } else {
                cut(c, -220, 60, 220, 60);
            }
            QVERIFY2(verdict(c).place == 0 && verdict(c).state == 2, name);
            sit();
            cut(c, -220, 70, 220, 50); // a hand that tilts
            QVERIFY2(verdict(c).place == 0, name);
            sit();
            // The side that hangs longest: Ada's style is shorter on one side already.
            const bool left = who == "ada";
            cut(c, left ? -220 : 10, 60, left ? -10 : 220, 60);
            QVERIFY2(verdict(c).place == (left ? 2u : 1u) && verdict(c).state < 2, name);
        }
        // Kofi's short curls are cut by rubbing over them.
        const QVariantMap kofi = door->visitor("kofi").value("visitor").toMap();
        Chair c;
        const auto rub = [&](float x0, float x1) {
            for (float y = 160; y >= -60; y -= 22)
                cut(c, x0, y, x1, y);
        };
        c.setCharacter(kofi);
        rub(-150, 150);
        QCOMPARE(verdict(c).place, 0u);
        QCOMPARE(verdict(c).state, 2u);
        // As on the owner's picture: nearly all gone on one side, thick on the other.
        c.setCharacter({});
        c.setCharacter(kofi);
        rub(10, 150);
        QCOMPARE(verdict(c).place, 1u);
        QCOMPARE(verdict(c).state, 1u);
        // A lock that was left in the middle of the cut hair.
        const QVariantMap nell = door->visitor("nell").value("visitor").toMap();
        c.setCharacter(nell);
        for (float y : {90.f, 60.f, 30.f, 0.f, -40.f}) {
            cut(c, -220, y, 30, y);
            cut(c, 130, y, 220, y);
        }
        QVERIFY(verdict(c).place != 0);
        QVERIFY(verdict(c).state < 2);
    }
    // The bubble shows the place, and Done works all the same.
    void anUnevenCutIsShownAsThatAndDoneStillWorks() {
        w->setProperty("pace", 0.5);
        QVERIFY(wisher()->ask("shorter"));
        QSignalSpy met(wisher(), &Wisher::fulfilled);
        chair->setProperty("tool", "cut");
        for (int x = 20; x <= 260; x += 30) { // one side only, as the player sees it
            chair->press(QPointF(x, -20));
            QTest::qWait(20);
            chair->release(false);
        }
        for (int y = -120; y <= 100 && wisher()->uneven().isEmpty(); y += 20) {
            chair->press(QPointF(20, y));
            for (int x = 40; x <= 260; x += 20) {
                chair->drag(QPointF(x, y));
                QTest::qWait(20);
            }
            chair->release(false);
        }
        QTRY_VERIFY_WITH_TIMEOUT(!wisher()->uneven().isEmpty(), 5000);
        QCOMPARE(met.count(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "nearly", 30000);
        QObject *hint = w->findChild<QObject *>("bubble-hint");
        QVERIFY(hint);
        QTRY_VERIFY_WITH_TIMEOUT(hint->property("visible").toBool(), 5000);
        QTest::qWait(300);
        picture("3-uneven");
        tap("done"); // uneven hair never holds the visitor back
        QCOMPARE(phase(), "goodbye");
        w->setProperty("pace", 0.02);
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        w->setProperty("pace", 0.05);
    }
    void aWishIsShownAndMetInPictures() {
        w->setProperty("pace", 0.5);
        QSignalSpy met(wisher(), &Wisher::fulfilled);
        QVERIFY(wisher()->ask("brush+#efcf6a"));
        QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "wish", 30000);
        QCOMPARE(wisher()->parts().size(), 2);
        picture("1-wish");
        w->setProperty("pace", 0.05);
        chair->setProperty("tool", "brush");
        chair->press(QPointF(0, -120));
        QCOMPARE(wisher()->showing(), ""); // never in the way of a tool in use
        chair->release(false);
        tapsUntil("never"); // all brushed, but not yet yellow: one half of the wish
        QCOMPARE(met.count(), 0);
        chair->setProperty("tool", "colour");
        chair->setProperty("colour", QColor("#efcf6a"));
        // Colour until it is nearly there, and look at the reminder that comes in the next pause.
        salon_Verdict v{};
        const std::vector<salon_Want> yellow{{5, 0xefcf6a}};
        for (int y = -170; y <= 250 && v.state < 1; y += 30)
            for (int x = -200; x <= 200 && v.state < 1; x += 40) {
                chair->press(QPointF(x, y));
                QTest::qWait(20);
                chair->release(false);
                chair->core().judge(yellow, v);
            }
        QCOMPARE(v.state, 1u);
        w->setProperty("pace", 0.5);
        chair->press(QPointF(0, -120));
        chair->release(false);
        QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "nearly", 30000);
        picture("2-nearly");
        for (int round = 0; round < 20 && !met.count(); round++)
            for (int y = -170; y <= 250 && !met.count(); y += 30)
                for (int x = -200; x <= 200 && !met.count(); x += 40) {
                    chair->press(QPointF(x, y));
                    QTest::qWait(20);
                    chair->release(false);
                }
        QCOMPARE(met.count(), 1);
        QCOMPARE(wisher()->showing(), "done");
        picture("3-done");
        chair->press(QPointF(0, -120)); // met once is met: it is not said again
        chair->release(false);
        QCOMPARE(met.count(), 1);
        tap("done"); // and Done works, wish or no wish
        QCOMPARE(phase(), "goodbye");
        QCOMPARE(wisher()->showing(), "");
        w->setProperty("pace", 0.02);
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        QTRY_VERIFY_WITH_TIMEOUT(!wisher()->wish().isEmpty() && wisher()->wish() != "brush+#efcf6a", 30000);
    }
    void aWishWaitsForATool() {
        w->setProperty("pace", 0.1);
        chair->setProperty("tool", "brush");
        chair->press(QPointF(0, -120)); // at work before the visitor has said anything
        QTRY_VERIFY_WITH_TIMEOUT(!wisher()->wish().isEmpty(), 30000);
        QCOMPARE(wisher()->showing(), "");
        QVERIFY(wisher()->ask("curly"));
        chair->release(false);
        QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "wish", 30000); // in the first pause
        chair->press(QPointF(0, -120));
        QCOMPARE(wisher()->showing(), "");
        chair->release(true); // the system took the touch away: the pause counts from here all the same
        QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "wish", 30000);
    }
    void everyVisitorHasWishesThatMakeSense() {
        QCOMPARE(wisher()->ask("a pony"), false);
        QCOMPARE(wisher()->ask("brush+curly+shorter"), false);
        QStringList jars;
        for (const QVariant &v : stations)
            if (v.toMap().contains("colour"))
                jars << v.toMap().value("colour").toString();
        QCOMPARE(jars.size(), 12);
        for (const QString name : {"nell", "juno", "kofi", "ada", "sami", "ruth"}) {
            const QString data = QStringLiteral(DATA "/visitors/");
            QVariantMap who = read(data + name + ".json");
            who["hair"] = read(data + name + "/hair3d.json");
            Chair other;
            other.setCharacter(who);
            Wisher hopes;
            hopes.setProperty("colours", jars);
            hopes.setChair(&other);
            const QStringList offers = hopes.offers();
            QVERIFY(offers.contains("brush") && offers.contains("shorter"));
            // Kofi's head is full of curls already. Nobody arrives curly enough in one piece to ask for straight hair.
            QCOMPARE(offers.contains("curly"), who.value("hairstyle") != "curls");
            QVERIFY(offers.size() > 20);
            QVERIFY(!offers.contains(who.value("hairColour").toString().toLower()));
        }
    }
    void visitorsSpeakWithTheStandInService() {
        Standin service;
        QTemporaryDir dir;
        talk::Key(dir.path() + "/key").save("test-key-not-real-0123456789abcdefghij");
        Voice voice(dir.path(), Speaker::service(service.url()), read(QStringLiteral(DATA "/voices.json")));
        voice.follow(chair, wisher(), door.data(), sounds.data());
        w->setProperty("voice", QVariant::fromValue<QObject *>(&voice));
        // The visitor in the chair, and ahead of time the next one.
        QTRY_VERIFY_WITH_TIMEOUT(service.count("/v1/t2a_v2") >= 2, 30000);
        QStringList asked;
        for (const auto &r : std::as_const(service.requests))
            if (r.path == "/v1/chat/completions")
                asked << Standin::facts(r).value("visitor").toObject().value("name").toString();
        QVERIFY(asked.contains("Juno") && asked.contains("Nell"));
        QTRY_VERIFY_WITH_TIMEOUT(wisher()->showing() == "wish", 30000);
        QTRY_VERIFY_WITH_TIMEOUT(heard().contains("voice"), 30000);
        // Nearly and done are fetched while the child plays.
        chair->press(QPointF(-150, -60));
        chair->drag(QPointF(150, -90));
        chair->release(false);
        QTRY_VERIFY_WITH_TIMEOUT(service.count("/v1/t2a_v2") >= 2 && service.count("/v1/chat/completions") >= 4, 30000);
        voice.removeKey();
        QTRY_VERIFY(!voice.hasKey());
        w->setProperty("voice", QVariant());
    }
    void everyMomentOfAVisitIsSpoken() {
        Visit v;
        visit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QVERIFY(wisher()->ask("brush"));
        work("colour", "#6e8f4a"); // green, which was not wished for
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.count("react") >= 1, 20000);
        work("cut");
        work("curl");
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.count("react") >= 2, 20000);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("compliment"), 20000);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("ask"), 20000);
        QVERIFY(tapsBrushUntilDone());
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("done"), 20000);
        const qsizetype before = v.moments.size();
        tap("done");
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.mid(before).contains("mirror"), 20000);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.mid(before).contains("bye"), 20000);
        QCOMPARE(QSet<QString>(v.texts.begin(), v.texts.end()).size(), v.texts.size()); // nothing twice
        // Never over each other, and the rest between remarks.
        for (qsizetype i = 1; i < v.at.size(); i++) {
            const bool remark = !QStringList{"greet", "done", "mirror", "bye"}.contains(v.moments[i]);
            QVERIFY2(v.at[i] - v.at[i - 1] >= 100 + (remark ? v.voice->rest : v.voice->gap) - 20, qPrintable(v.moments.join(' ')));
        }
        // Every request says what happened and who is asking.
        bool colour = false;
        for (const auto &r : std::as_const(v.service.requests)) {
            if (r.path != "/v1/chat/completions")
                continue;
            const QJsonObject f = Standin::facts(r);
            QVERIFY(!f.value("visitor").toObject().value("character").toString().isEmpty());
            for (const QJsonValue &h : f.value("happened").toArray())
                colour |= h.toObject().value("colour") == "green" && h.toObject().value("did") == "coloured";
        }
        QVERIFY(colour);
        w->setProperty("voice", QVariant());
    }
    void aStaleRemarkIsDroppedAndNothingStartsDuringAStroke() {
        Visit v;
        visit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QVERIFY(wisher()->ask("brush"));
        v.voice->rest = 60000; // too soon after the hello for anything else
        v.voice->lull = 60000;
        work("colour", "#6e8f4a");
        QTest::qWait(800);
        work("brush"); // the green is old news now
        v.voice->rest = 0;
        QTest::qWait(1500);
        QVERIFY2(!v.moments.contains("react"), qPrintable(v.moments.join(' ')));
        const qsizetype heard = v.moments.size();
        v.voice->rest = 1500;
        work("curl"); // first curls: the same tool again keeps the remark waiting
        chair->press(QPointF(-150, -60));
        QTest::qWait(2500);
        QCOMPARE(v.moments.size(), heard); // not during a stroke
        chair->release(false);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("react"), 10000); // and when the finger lifts
        w->setProperty("voice", QVariant());
    }
    void aHelloComesAlsoWhenTheServiceIsSlow() {
        Visit v;
        v.service.delay = 1000; // the picture is shown before the words are there
        visit(v);
        v.voice->patience = 3500;
        QTRY_VERIFY_WITH_TIMEOUT(wisher()->showing() == "wish", 30000);
        QTRY_VERIFY2_WITH_TIMEOUT(v.moments.contains("greet"), qPrintable(wisher()->wish()), 14000);
        w->setProperty("voice", QVariant());
    }
    void aReactionNamesTheColourThatWasJustUsed() {
        Visit v;
        visit(v);
        v.service.words = [](const QJsonObject &facts) {
            const QString wish = facts.value("wishes").toArray().at(0).toString();
            const QJsonArray h = facts.value("happened").toArray();
            const QString colour = h.isEmpty() ? QString() : h.last().toObject().value("colour").toString();
            const QString say = facts.value("moment") == "react" ? "Ooh, " + colour + "!" : "Hello, " + QString(wish).replace('+', " and ") + " please!";
            return QString::fromUtf8(QJsonDocument(QJsonObject{{"wish", wish}, {"say", say}}).toJson());
        };
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QVERIFY(wisher()->ask("brush"));
        v.voice->lull = 60000;
        v.voice->rest = 60000;
        work("colour", "#6e8f4a"); // green
        QTest::qWait(1000);
        v.voice->rest = 1500;
        work("colour", "#e27d93"); // then pink
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("react"), 10000);
        QCOMPARE(v.texts.last(), "Ooh, pink!");
        w->setProperty("voice", QVariant());
    }
    void mutedNothingIsFetched() {
        sounds->setMuted(true);
        Visit v;
        visit(v);
        QTRY_VERIFY_WITH_TIMEOUT(!wisher()->wish().isEmpty(), 30000);
        work("colour", "#6e8f4a");
        tap("done");
        QTest::qWait(1500);
        QCOMPARE(v.service.requests.size(), 0);
        w->setProperty("voice", QVariant());
        sounds->setMuted(false);
    }
    void aGoodbyeGoesOnAsTheNextVisitorComes() {
        sounds->say(std::vector<int16_t>(48000, 100));
        sounds->bell();
        sounds->hush();
        QCOMPARE(heard(), QStringList{"voice"});
    }
    void aVoiceNeverBringsTheSameWishTwiceInARow() {
        Standin service; // always wants the same
        service.words = [](const QJsonObject &) { return QStringLiteral("{\"wish\": \"shorter\", \"say\": \"Cut my hair, please!\"}"); };
        QTemporaryDir dir;
        talk::Key(dir.path() + "/key").save("test-key-not-real-0123456789abcdefghij");
        Voice voice(dir.path(), Speaker::service(service.url()), read(QStringLiteral(DATA "/voices.json")));
        voice.follow(chair, wisher(), door.data(), sounds.data());
        w->setProperty("pace", 0.2);
        QString last;
        for (int i = 0; i < 4; i++) {
            QTRY_COMPARE_WITH_TIMEOUT(wisher()->showing(), "wish", 30000);
            QVERIFY(wisher()->wish() != last);
            last = wisher()->wish();
            tap("done");
            QTRY_COMPARE_WITH_TIMEOUT(phase(), "coming", 30000);
            QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        }
    }
    void switchedOffTheHelperIsNeverStarted() {
        Visit v;
        talkingVisit(v, false);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QCOMPARE(v.voice->mic(), "");
        QVERIFY(!w->findChild<QQuickItem *>("talk-button")->isVisible());
        QVERIFY(!QFile::exists(v.dir.path() + "/log"));
        for (const auto &r : std::as_const(v.service.requests))
            QVERIFY(!r.body.contains("heard") && !r.body.contains("answer:"));
        v.voice->setTalking(true); // the grown-up's switch
        QTRY_COMPARE_WITH_TIMEOUT(v.voice->mic(), "ready", 10000);
        for (QQuickItem *item : w->contentItem()->childItems())
            if (item->objectName() == "grownups") { // the panel, with everything that talking adds to it
                item->setProperty("page", "panel");
                picture("9-panel");
                auto *panel = item->findChild<QQuickItem *>("grownups-panel");
                QVERIFY(panel);
                QTRY_VERIFY2(panel->height() > 0 && panel->height() <= item->height() - 16, qPrintable(QString::number(panel->height())));
                item->setProperty("page", "");
            }
        v.voice->setTalking(false);
        QTRY_COMPARE(v.voice->mic(), "");
        w->setProperty("voice", QVariant());
    }
    // The panel with everything that talking adds, on the iPad's window both ways, with the text as it is and larger.
    void theGrownUpsPanelFitsBothWays() {
        Visit v;
        talkingVisit(v, false);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        v.voice->setTalking(true);
        QTRY_COMPARE_WITH_TIMEOUT(v.voice->mic(), "ready", 10000);
        QQuickItem *area = nullptr;
        for (QQuickItem *item : w->contentItem()->childItems())
            if (item->objectName() == "grownups")
                area = item;
        QVERIFY(area);
        // Every text, shown or not, and its size as built.
        QList<std::pair<QQuickItem *, int>> texts;
        std::function<void(QQuickItem *)> collect = [&](QQuickItem *item) {
            if (item->property("text").isValid() && item->property("font").isValid())
                texts << std::pair{item, item->property("font").value<QFont>().pixelSize()};
            for (QQuickItem *child : item->childItems())
                collect(child);
        };
        area->setProperty("page", "panel");
        collect(area);
        const auto found = [&](const QString &start) -> QQuickItem * {
            for (const auto &[item, size] : std::as_const(texts))
                if (item->property("text").toString().startsWith(start))
                    return item;
            return nullptr;
        };
        QQuickItem *title = found("For grown-ups"), *close = found("Close");
        QVERIFY(title && close);
        close = close->parentItem(); // the button
        const auto inside = [&](QQuickItem *item) {
            const QRectF r = item->mapRectToItem(area, item->boundingRect());
            return item->isVisible() && r.height() > 0 && area->boundingRect().contains(r);
        };
        for (const double larger : {1.0, 1.5})
            for (const QSize size : {QSize(1080, 810), QSize(810, 1080)}) {
                for (const auto &[item, pixels] : std::as_const(texts)) {
                    QFont font = item->property("font").value<QFont>();
                    font.setPixelSize(qRound(pixels * larger));
                    item->setProperty("font", font);
                }
                w->resize(size);
                QTRY_COMPARE(area->size(), QSizeF(size));
                QTest::qWait(300); // the layout settles
                const QString what = QStringLiteral("%1 x %2, text x %3").arg(size.width()).arg(size.height()).arg(larger);
                picture(qPrintable(QStringLiteral("panel-%1x%2-text%3").arg(size.width()).arg(size.height()).arg(qRound(larger * 100))));
                QVERIFY2(inside(title), qPrintable("the title is cut off at " + what));
                QVERIFY2(inside(close), qPrintable("Close is cut off at " + what));
                // What does not fit between them is reached by dragging: the last button comes into sight.
                QQuickItem *scroll = area->findChild<QQuickItem *>("grownups-scroll");
                QQuickItem *last = found("+")->parentItem(), *view = scroll ? scroll : area;
                const auto inView = [&] { return view->boundingRect().adjusted(0, -1, 0, 1).contains(last->mapRectToItem(view, last->boundingRect())); };
                if (scroll && !inView()) {
                    const QPoint from = scroll->mapToScene({scroll->width() / 2, scroll->height() - 10}).toPoint();
                    for (double was = -1; !inView() && scroll->property("contentY").toDouble() > was;) { // to its end
                        was = scroll->property("contentY").toDouble();
                        QTest::touchEvent(w, screen).press(1, from).commit();
                        for (int step = 1; step <= 10; step++) {
                            QTest::qWait(16);
                            QTest::touchEvent(w, screen).move(1, from - QPoint(0, step * 30)).commit();
                        }
                        QTest::touchEvent(w, screen).release(1, from - QPoint(0, 300)).commit();
                        QTest::qWait(600);
                    }
                }
                QVERIFY2(inView(), qPrintable("the last button stays out of sight at " + what));
                for (const auto &[item, pixels] : std::as_const(texts)) { // nothing is cut off at the sides
                    const QRectF r = item->mapRectToItem(view, item->boundingRect());
                    if (item->isVisible() && r.width() > 0)
                        QVERIFY2(r.left() >= -1 && r.right() <= view->width() + 1,
                                 qPrintable(item->property("text").toString().left(30) + " is cut off at the side at " + what));
                }
                if (scroll)
                    scroll->setProperty("contentY", 0);
            }
        QCOMPARE(area->property("page").toString(), "panel"); // dragging pressed nothing
        v.voice->setTalking(false);
        w->setProperty("voice", QVariant());
    }
    void anAnswerIsHeardAndChangesTheWishAndIsNotKept() {
        logged.clear();
        qInstallMessageHandler(keepLog);
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QTRY_COMPARE(v.voice->mic(), "ready");
        QVERIFY(wisher()->ask("brush"));
        put(v.dir.path() + "/said", "Do you want pink?");
        const qsizetype before = v.moments.size();
        QTest::touchEvent(w, screen).press(5, talkButton());
        QTRY_COMPARE(v.voice->mic(), "listening");
        QTRY_COMPARE(v.voice->loudness(), 5);
        QVERIFY(!chair->seated()); // the hair rests while somebody speaks
        picture("6-listening");
        QVERIFY(sounds->mixer().playing().empty()); // and nothing is said
        QCOMPARE(v.moments.size(), before);
        QTest::qWait(500); // held: longer than a tap
        QTest::touchEvent(w, screen).release(5, talkButton());
        QTRY_VERIFY(get(v.dir.path() + "/log").endsWith("hold\nstop\n"));
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("answer"), 20000);
        QVERIFY(chair->seated());
        QCOMPARE(wisher()->wish(), "#e27d93"); // "Do you want pink?" changes the bubble
        QCOMPARE(wisher()->showing(), "wish");
        picture("7-answered");
        QCOMPARE(answers(v.service), 1);
        for (const auto &r : std::as_const(v.service.requests))
            if (r.path == "/v1/chat/completions" && Standin::facts(r).value("moment") == "answer") {
                QCOMPARE(Standin::facts(r).value("heard").toString(), "do you want pink");
                QCOMPARE(Standin::facts(r).value("wishes").toArray(), QJsonArray({"brush", "pink"}));
            }
        say(v, "no blue thank you"); // "no": the wish stays
        QTRY_COMPARE_WITH_TIMEOUT(v.moments.count("answer"), 2, 20000);
        QCOMPARE(wisher()->wish(), "#e27d93");
        // Neither what was said nor the answer is in any file or in the log.
        QDirIterator files(v.dir.path(), QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString file = files.next();
            if (file.endsWith("/said") || file.endsWith("/ear.sh")) // the stand-in's own
                continue;
            const QByteArray bytes = get(file);
            QVERIFY2(!bytes.contains("want pink") && !bytes.contains("that sounds lovely"), qPrintable(file));
        }
        QVERIFY(!QDir(v.dir.path() + "/sentences/Juno/answer").exists());
        qInstallMessageHandler(nullptr);
        for (const QString &line : std::as_const(logged))
            QVERIFY(!line.contains("pink") && !line.contains("sounds lovely"));
        w->setProperty("voice", QVariant());
    }
    void aTapStopsByItselfAndHeldBackWordsAreNotSent() {
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QTRY_COMPARE(v.voice->mic(), "ready");
        put(v.dir.path() + "/said", "My name is Sally");
        QTest::touchEvent(w, screen).press(5, talkButton());
        QTest::touchEvent(w, screen).release(5, talkButton());
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("fixed"), 20000);
        QTRY_VERIFY(get(v.dir.path() + "/log").endsWith("hold\ntap\n"));
        QCOMPARE(v.texts.last(), "Hee hee! I love talking about my hair!");
        say(v, "I am scared");
        QTRY_COMPARE_WITH_TIMEOUT(v.texts.last(), "Oh! Please tell your grown-up.", 20000);
        say(v, "");
        QTRY_COMPARE_WITH_TIMEOUT(v.texts.last(), "Pardon? Say it again, please!", 20000);
        QCOMPARE(answers(v.service), 0); // no sentence was asked for
        for (const auto &r : std::as_const(v.service.requests))
            QVERIFY(!r.body.contains("Sally") && !r.body.contains("scared"));
        w->setProperty("voice", QVariant());
    }
    void anAnswerAfterDoneOrForTheLastVisitorIsNotHeard() {
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QTRY_COMPARE(v.voice->mic(), "ready");
        v.service.delay = 700;
        say(v, "do you like dinosaurs");
        QTRY_COMPARE(v.voice->picture(), "dots");
        QTRY_COMPARE(answers(v.service), 1);
        tap("done");
        QCOMPARE(v.voice->picture(), "");
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "coming", 30000);
        QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
        QTest::qWait(2500);
        QVERIFY(!v.moments.contains("answer"));
        w->setProperty("voice", QVariant());
    }
    void aLateAnswerIsBridgedAndAVeryLateOneDropped() {
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QTRY_COMPARE(v.voice->mic(), "ready");
        v.service.delay = 900;
        v.voice->think = 100;
        v.voice->giveUp = 1200; // the sentence and its sound take 1800
        say(v, "do you like dinosaurs");
        QTRY_COMPARE_WITH_TIMEOUT(v.texts.last(), "Ooh, I like it here!", 20000);
        QVERIFY(v.service.count("/v1/t2a_v2") > 0);
        bool thought = false;
        for (const auto &r : std::as_const(v.service.requests))
            thought |= r.body.contains("Hmm, let me think!");
        QVERIFY(thought);
        QVERIFY(!v.moments.contains("answer"));
        w->setProperty("voice", QVariant());
    }
    void theHelperWaitsWhileTheChipIsHotOrHairIsWorkedOn() {
        Visit v;
        put(v.dir.path() + "/slow", "");
        int degrees = Ear::Warm + 1;
        talkingVisit(v);
        Ear *ear = v.voice->ear();
        ear->temperature = [&] { return degrees; };
        ear->settle = 200;
        QTRY_COMPARE(v.voice->mic(), "loading");
        QTest::qWait(2 * Ear::Turn);
        for (int i = 0; i < 30; i++) { // too hot: not one piece
            QVERIFY(ear->paused());
            QTest::qWait(20);
        }
        degrees = Ear::Warm; // as warm as between two strokes: it loads, in pieces with rests between them
        for (int i = 0; i < 2; i++) {
            QTRY_VERIFY(!ear->paused());
            QTRY_VERIFY(ear->paused());
        }
        degrees = 0; // no temperature to be read: straight through
        QTRY_VERIFY(!ear->paused());
        QTest::qWait(2 * Ear::Turn);
        QVERIFY(!ear->paused());
        chair->press(QPointF(-150, -60));
        QTRY_VERIFY(ear->paused());
        chair->drag(QPointF(150, -90));
        chair->release(false);
        QVERIFY(ear->paused()); // a moment longer
        QTRY_VERIFY(!ear->paused());
        QFile::remove(v.dir.path() + "/slow");
        QTRY_COMPARE_WITH_TIMEOUT(v.voice->mic(), "ready", 10000);
        degrees = 90; // loaded: it stays as it is
        QTest::qWait(500);
        QVERIFY(!ear->paused());
        v.voice->left = 200;
        v.voice->awake(false); // the window was left
        QTRY_COMPARE(ear->state(), Ear::Off);
        degrees = 50;
        v.voice->awake(true);
        QTRY_COMPARE_WITH_TIMEOUT(v.voice->mic(), "ready", 10000);
        v.voice->setLimit(10);
        QTRY_COMPARE(v.voice->mic(), "tired");
        picture("8-tired");
        w->setProperty("voice", QVariant());
    }
    void aHelperThatIsReadyWhileAStrokeStopsItGoesOn() {
        Visit v;
        put(v.dir.path() + "/slow", "");
        put(v.dir.path() + "/said", "do you like dinosaurs");
        talkingVisit(v);
        v.voice->ear()->temperature = [] { return 0; }; // straight through, without the rests
        QTRY_COMPARE(v.voice->mic(), "loading");
        QTRY_VERIFY(QFile::exists(v.dir.path() + "/log"));
        QFile::remove(v.dir.path() + "/slow");
        QThread::msleep(400); // its "ready" is written, and not read yet
        chair->press(QPointF(0, 0));
        QVERIFY(v.voice->ear()->paused());
        chair->release(false);
        QTRY_COMPARE(v.voice->mic(), "ready");
        v.voice->press();
        QTest::qWait(500);
        v.voice->release();
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("answer"), 8000);
        w->setProperty("voice", QVariant());
    }
    void wordsOfThePressBeforeDoNotEndThisOne() {
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        QTRY_COMPARE(v.voice->mic(), "ready");
        put(v.dir.path() + "/said", "do you like dinosaurs");
        v.voice->press();
        QTest::qWait(500);
        v.voice->release();
        QThread::msleep(300); // the words are written, and not read yet
        v.voice->press();     // and the child presses again
        QCOMPARE(v.voice->mic(), "listening");
        QTest::qWait(500);
        QCOMPARE(v.voice->mic(), "listening"); // else the helper would listen on without anybody knowing
        QCOMPARE(answers(v.service), 0);
        v.voice->release();
        QTRY_VERIFY(get(v.dir.path() + "/log").endsWith("hold\nstop\ncancel\nhold\nstop\n"));
        QTRY_COMPARE_WITH_TIMEOUT(answers(v.service), 1, 10000);
        w->setProperty("voice", QVariant());
    }
    void aHelperThatFailsOrFallsSilentIsGivenUp() {
        for (const bool refuses : {true, false}) {
            Visit v;
            talkingVisit(v, false);
            const QString pid = v.dir.path() + "/pid";
            put(v.dir.path() + "/ear.sh", "#!/bin/sh\necho $$ > \"" + pid.toUtf8() + "\"\n"
                + (refuses ? "echo error network\n" : "echo ready\n") + "exec sleep 60\n");
            v.voice->ear()->patience = 400;
            v.voice->setTalking(true);
            if (!refuses) {
                QTRY_COMPARE(v.voice->mic(), "ready");
                v.voice->press();
                QCOMPARE(v.voice->mic(), "listening");
                QVERIFY(!chair->seated());
            }
            QTRY_VERIFY(v.voice->ear()->failed());
            QCOMPARE(v.voice->mic(), "");
            QVERIFY(chair->seated()); // the tools work again
            QVERIFY(!QFile::exists("/proc/" + QString::fromLatin1(get(pid).trimmed())));
            w->setProperty("voice", QVariant());
        }
    }
    void undoRestsWhileTheChildSpeaks() {
        Visit v;
        talkingVisit(v);
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        work("cut");
        QTRY_COMPARE(v.voice->mic(), "ready");
        const float cut = total();
        v.voice->press();
        QTRY_COMPARE(v.voice->mic(), "listening");
        tap("undo");
        QCOMPARE(total(), cut);
        v.voice->cancel();
        QTRY_COMPARE(v.voice->mic(), "ready");
        tap("undo");
        QVERIFY(total() > cut);
        w->setProperty("voice", QVariant());
    }
    void aKeyThatComesAfterTheGreetingStillGetsOneSpoken() {
        Visit v;
        visit(v);
        v.voice->removeKey();
        QTRY_VERIFY(!v.voice->hasKey());
        v.moments.clear();
        QTRY_VERIFY_WITH_TIMEOUT(wisher()->greeted(), 30000);
        v.voice->saveKey("test-key-not-real-0123456789abcdefghij");
        QTRY_VERIFY_WITH_TIMEOUT(v.moments.contains("greet"), 30000);
        w->setProperty("voice", QVariant());
    }
    void theCogOpensWithATapAndTheNumbersKeepAChildOut() {
        QQuickItem *grownups = nullptr;
        for (QQuickItem *item : w->contentItem()->childItems())
            if (item->objectName() == "grownups")
                grownups = item;
        QVERIFY(grownups);
        QTemporaryDir dir;
        Voice voice(dir.path(), Speaker::service("http://127.0.0.1:1"), {});
        w->setProperty("voice", QVariant::fromValue<QObject *>(&voice));
        const auto page = [&] { return grownups->property("page").toString(); };
        const QPoint button(52, 758);
        QTest::touchEvent(w, screen).press(1, button); // a finger that wobbles a little
        QTest::touchEvent(w, screen).move(1, button + QPoint(9, -7));
        QTest::touchEvent(w, screen).release(1, button + QPoint(9, -7));
        QCOMPARE(page(), "ask");
        QVERIFY(!chair->seated()); // nothing behind it can be touched
        QVERIFY(!chair->canUndo()); // and nothing of it reached the hair
        const QVariantList code = grownups->property("code").toList();
        QMetaObject::invokeMethod(grownups, "press", Q_ARG(QVariant, (code[0].toInt() + 1) % 10));
        QCOMPARE(page(), "");
        QVERIFY(chair->seated());
        QTest::mouseClick(w, Qt::LeftButton, {}, button);
        QCOMPARE(page(), "ask");
        for (const QVariant &digit : grownups->property("code").toList())
            QMetaObject::invokeMethod(grownups, "press", Q_ARG(QVariant, digit));
        QCOMPARE(page(), "panel");
        picture("5-grownups");
        QMetaObject::invokeMethod(grownups, "close");
        w->setProperty("voice", QVariant());
    }
    // The limit of the light setting. Something asks for a picture all the time, as swinging hair does.
    void thirtyPicturesASecondAndTheThreadStaysFree() {
        new Pace(w);
        bool again = true;
        int pictures = 0;
        connect(w, &QQuickWindow::frameSwapped, this, [&] { ++pictures; });
        connect(w, &QQuickWindow::afterAnimating, this, [&] { if (again) w->update(); });
        w->update();
        QTest::qWait(500);
        // A short timer on the window's thread stands for the finger: how long does it ever wait?
        QElapsedTimer since;
        qint64 longest = 0;
        QTimer finger;
        finger.setTimerType(Qt::PreciseTimer);
        connect(&finger, &QTimer::timeout, this, [&] { longest = std::max(longest, since.restart()); });
        pictures = 0;
        since.start();
        finger.start(5);
        QElapsedTimer whole;
        whole.start();
        QTest::qWait(2000);
        const double rate = pictures * 1000.0 / whole.elapsed();
        finger.stop();
        qInfo("%.1f pictures a second, the thread was away for %lld ms at most", rate, longest);
        QVERIFY(rate > 24 && rate < 32);
        QVERIFY(longest < 25); // a thread that sleeps until the next picture is due is away for about thirty
        // One request on its own, too early, is held back and not lost.
        again = false;
        QTest::qWait(200);
        pictures = 0;
        w->update();
        QTRY_VERIFY(pictures >= 1);
        const int first = pictures;
        w->update();
        QTRY_VERIFY(pictures > first);
        // Nor does a window that was away stay still.
        w->hide();
        QTest::qWait(200);
        again = true;
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w));
        pictures = 0;
        w->update();
        QTRY_VERIFY(pictures > 10);
        w->disconnect(this);
    }
    // Run by the test "faces" under a virtual X screen: Qt Quick 3D draws nothing with the software backend.
    void everyFaceKeepsItsHeadAndIsItsOwn() {
        if (w->rendererInterface()->graphicsApi() == QSGRendererInterface::Software)
            QSKIP("no 3D with the software backend: the test \"faces\" runs this one");
        QQuickItem *seat = w->findChild<QQuickItem *>("seat");
        QVERIFY(seat);
        QTest::qWait(2000);
        // The face from the brows to the chin, which no hair and nothing that moves by itself covers.
        auto face = [&](const char *pose) {
            seat->setProperty("hold", pose);
            QTest::qWait(900); // the change is eased
            const QImage all = w->grabWindow();
            const QString folder = qEnvironmentVariable("SALON_SHOTS");
            if (!folder.isEmpty())
                all.save(folder + "/face-" + pose + ".png");
            return all.copy(390 - 70, 242 - 30, 140, 120).convertToFormat(QImage::Format_RGB32);
        };
        // How many parts in a hundred of the picture differ clearly.
        auto differs = [](const QImage &a, const QImage &b) {
            int n = 0;
            for (int y = 0; y < a.height(); y++)
                for (int x = 0; x < a.width(); x++) {
                    const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
                    n += std::abs(qRed(p) - qRed(q)) + std::abs(qGreen(p) - qGreen(q)) + std::abs(qBlue(p) - qBlue(q)) > 48;
                }
            return 100.0 * n / (a.width() * a.height());
        };
        const QImage calm = face("calm"), surprise = face("surprise"), delight = face("delight"), blink = face("blink");
        const double s = differs(calm, surprise), d = differs(calm, delight), b = differs(calm, blink);
        const double sd = differs(surprise, delight);
        qInfo("differs from calm: surprise %.1f, delight %.1f, blink %.1f; surprise from delight %.1f", s, d, b, sd);
        // Each changes something, and none of them as much as a head that is gone.
        for (const double part : {s, d, b, sd})
            QVERIFY(part > 0.3);
        for (const double part : {s, d, b})
            QVERIFY(part < 25);
    }
    void everybodyInTurnRoundAfterRound() {
        w->setProperty("pace", 0.02);
        const QStringList turns{"juno", "nell", "sami", "ada", "ruth", "kofi"};
        int after = 0;
        for (int round = 0; round < 3; round++) {
            for (int i = 0; i < 6; i++) {
                QCOMPARE(name(), turns[i]);
                stroke("cut", QPoint(330, 200), QPoint(600, 320));
                lift(QPoint(600, 320));
                tap("done");
                QTRY_COMPARE(phase(), "goodbye");
                QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
                QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
                QCOMPARE(lying(), 0); // the next one finds a swept floor
                QCOMPARE(chair->core().crashes(), 0);
            }
            if (round == 1)
                after = megabytes();
        }
        qInfo("memory after 2 rounds %d MB, after 3 rounds %d MB", after, megabytes());
        QVERIFY(megabytes() - after < 30);
    }
};
QStringList WindowTest::logged;
QTEST_MAIN(WindowTest)
#include "window_test.moc"
