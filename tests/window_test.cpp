// The real window with its tool tiles: a second finger on a tile during a stroke changes nothing.
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTest>
#include "chair.h"

class WindowTest : public QObject {
    Q_OBJECT
    QPointingDevice *screen = QTest::createTouchDevice();
    QScopedPointer<QQmlApplicationEngine> engine;
    QQuickWindow *w = nullptr;
    Chair *chair = nullptr;
    QVariantList stations;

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
        const QString look = data.absoluteFilePath("looks/workshop"), who = data.absoluteFilePath("characters/first");
        const QVariantMap l = read(look + "/look.json");
        stations = l.value("layouts").toMap().value("landscape").toMap().value("stations").toList();
        engine.reset(new QQmlApplicationEngine);
        engine->setInitialProperties({{"look", l}, {"visitor", read(who + ".json")},
            {"lookFolder", QUrl::fromLocalFile(look)}, {"visitorFolder", QUrl::fromLocalFile(who)}});
        engine->loadFromModule("OmaSalon", "Main");
        QVERIFY(!engine->rootObjects().isEmpty());
        w = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        w->resize(1080, 810);
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w));
        chair = w->property("chair").value<Chair *>();
    }
    void cleanup() { engine.reset(); }

    void aTileTappedWhenNothingHappensWorks() {
        QTest::touchEvent(w, screen).press(1, tile("colour"));
        QTest::touchEvent(w, screen).release(1, tile("colour"));
        QCOMPARE(chair->tool(), "colour");
    }
    void aPalmOnAToolDuringACutChangesNothing() {
        const float before = total();
        QTest::touchEvent(w, screen).press(1, QPoint(470, 400));
        QTest::touchEvent(w, screen).move(1, QPoint(560, 400));
        const float cut = total();
        QVERIFY(cut < before);
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("curl"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("curl"));
        QVERIFY(chair->busy());
        QCOMPARE(chair->tool(), "cut");
        QCOMPARE(total(), cut);
        QTest::touchEvent(w, screen).release(1, QPoint(560, 400));
        QCOMPARE(total(), cut);
    }
    void aPalmOnUndoDuringACutChangesNothing() {
        QTest::touchEvent(w, screen).press(1, QPoint(470, 400)).commit();
        QTest::touchEvent(w, screen).release(1, QPoint(560, 400));
        const float first = total();
        QTest::touchEvent(w, screen).press(1, QPoint(300, 420));
        QTest::touchEvent(w, screen).move(1, QPoint(230, 420));
        const float second = total();
        QVERIFY(second < first);
        QTest::touchEvent(w, screen).stationary(1).press(2, tile("undo"));
        QTest::touchEvent(w, screen).stationary(1).release(2, tile("undo"));
        QVERIFY(chair->busy());
        QCOMPARE(total(), second);
        QTest::touchEvent(w, screen).release(1, QPoint(230, 420));
        QCOMPARE(total(), second);
        chair->undo();
        QCOMPARE(total(), first);
    }
};
QTEST_MAIN(WindowTest)
#include "window_test.moc"
