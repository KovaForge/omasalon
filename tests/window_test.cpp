// The real window with its tool tiles: a second finger on a tile during a stroke changes nothing.
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTest>
#include "chair.h"
#include "door.h"
#include "parts.h"
#include "sounds.h"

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
private slots:
    void init() {
        const QDir data(DATA);
        const QString look = data.absoluteFilePath("looks/workshop"), who = data.absoluteFilePath("visitors/juno");
        const QVariantMap l = read(look + "/look.json");
        QVariantMap person = read(who + ".json");
        person["hair"] = read(who + "/hair.json");
        stations = l.value("layouts").toMap().value("landscape").toMap().value("stations").toList();
        sounds.reset(new Sounds(data.absoluteFilePath("sounds"))); // never opened: nothing is heard
        door.reset(new Door(data.absolutePath(), "juno", QString())); // turns go on, nothing is saved
        engine.reset(new QQmlApplicationEngine);
        engine->addImageProvider("part", new Parts);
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
        const float cut = total();
        QVERIFY(cut < before);
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("curl"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("curl"));
        QVERIFY(chair->busy());
        QCOMPARE(chair->tool(), "cut");
        QCOMPARE(total(), cut);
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
            who["hair"] = read(name + "/hair.json");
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
        const float second = total();
        QVERIFY(second < first);
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("undo"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("undo"));
        QVERIFY(chair->busy());
        QCOMPARE(total(), second);
        QTest::touchEvent(w, screen).release(1, QPoint(230, 340));
        QVERIFY(total() <= second);
        chair->undo();
        QCOMPARE(total(), first);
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
    void everybodyInTurnRoundAfterRound() {
        w->setProperty("pace", 0.02);
        QQuickItem *litter = w->findChild<QQuickItem *>("litter");
        QVERIFY(litter);
        const QStringList turns{"juno", "nell", "sami", "ada", "ruth", "kofi"};
        int after = 0;
        QList<int> dropped;
        for (int round = 0; round < 3; round++) {
            for (int i = 0; i < 6; i++) {
                QCOMPARE(name(), turns[i]);
                stroke("cut", QPoint(330, 200), QPoint(600, 320));
                lift(QPoint(600, 320));
                tap("done");
                QTRY_COMPARE(phase(), "goodbye");
                QTRY_COMPARE_WITH_TIMEOUT(phase(), "here", 30000);
                QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
                if (round == 0)
                    dropped << int(litter->childItems().size());
                else
                    QCOMPARE(int(litter->childItems().size()), dropped[i]);
                QCOMPARE(chair->core().crashes(), 0);
            }
            if (round == 1)
                after = megabytes();
        }
        qInfo("memory after 2 rounds %d MB, after 3 rounds %d MB", after, megabytes());
        QVERIFY(megabytes() - after < 30);
    }
};
QTEST_MAIN(WindowTest)
#include "window_test.moc"
