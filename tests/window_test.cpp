// The real window with its tool tiles: a second finger on a tile during a stroke changes nothing.
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTest>
#include "chair.h"
#include "sounds.h"

class WindowTest : public QObject {
    Q_OBJECT
    QPointingDevice *screen = QTest::createTouchDevice();
    QScopedPointer<QQmlApplicationEngine> engine;
    QQuickWindow *w = nullptr;
    Chair *chair = nullptr;
    QVariantList stations;
    QScopedPointer<Sounds> sounds;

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
        engine.reset(new QQmlApplicationEngine);
        engine->setInitialProperties({{"look", l}, {"visitor", person},
            {"lookFolder", QUrl::fromLocalFile(look)}, {"visitorFolder", QUrl::fromLocalFile(who)},
            {"sounds", QVariant::fromValue<QObject *>(sounds.data())}});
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
};
QTEST_MAIN(WindowTest)
#include "window_test.moc"
