// What a finger may do to the game: one works, a second one and a touch that the system takes away change nothing.
#include <QJsonDocument>
#include <QFile>
#include <QQuickWindow>
#include <QTest>
#include "chair.h"

class TouchTest : public QObject {
    Q_OBJECT
    QPointingDevice *screen = QTest::createTouchDevice();
    QQuickWindow w;
    Chair *chair = nullptr;
    float total() const {
        float t = 0;
        for (unsigned i = 0; i < chair->core().state().strands; i++) t += chair->core().state().look.length[i];
        return t;
    }
    unsigned blueness() const { // the sum of the blue in all the hair
        unsigned t = 0;
        for (unsigned i = 0; i < chair->core().state().strands * 16; i++) t += chair->core().state().look.style[i].colour & 0xff;
        return t;
    }
private slots:
    void init() {
        QFile f(CHARACTER);
        QVERIFY(f.open(QIODevice::ReadOnly));
        w.resize(1080, 810);
        chair = new Chair;
        chair->setParentItem(w.contentItem()); // after it exists, as QML does it: then it hears of the window
        chair->setSize(w.size());
        chair->setProperty("origin", QPointF(390, 242));
        chair->setCharacter(QJsonDocument::fromJson(f.readAll()).toVariant().toMap());
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
    }
    void cleanup() { delete chair; }

    void aFingerCuts() {
        const float before = total();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 400));
        QTest::touchEvent(&w, screen).move(1, QPoint(600, 400));
        QVERIFY(chair->busy());
        QTest::touchEvent(&w, screen).release(1, QPoint(600, 400));
        QVERIFY(!chair->busy());
        QVERIFY(total() < before);
        QVERIFY(chair->canUndo());
        chair->undo();
        QCOMPARE(total(), before);
    }
    void aSecondFingerChangesNothing() {
        QTest::touchEvent(&w, screen).press(1, QPoint(800, 100));
        const float before = total();
        QTest::touchEvent(&w, screen).stationary(1).press(2, QPoint(470, 400));
        QTest::touchEvent(&w, screen).stationary(1).move(2, QPoint(600, 400));
        QTest::touchEvent(&w, screen).stationary(1).release(2, QPoint(600, 400));
        QVERIFY(chair->busy());
        QCOMPARE(total(), before);
        QTest::touchEvent(&w, screen).release(1, QPoint(800, 100));
        QVERIFY(!chair->canUndo());
    }
    void aTouchThatIsTakenAwayLeavesNothing() {
        const float before = total();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 400));
        QTest::touchEvent(&w, screen).move(1, QPoint(600, 400));
        QVERIFY(total() < before);
        QTouchEvent cancel(QEvent::TouchCancel, screen);
        QCoreApplication::sendEvent(&w, &cancel);
        QVERIFY(!chair->busy());
        QCOMPARE(total(), before);
        QVERIFY(!chair->canUndo());
    }
    void aBrushHeldStillGoesOnWorking() {
        chair->setProperty("colour", QColor("#4f9fd6"));
        chair->setProperty("tool", "colour");
        const QVariantList before = chair->crown();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 120)); // on top of the head
        const unsigned first = blueness();
        QTRY_VERIFY(blueness() > first + 3000);
        QTest::touchEvent(&w, screen).release(1, QPoint(470, 120));
        QVERIFY(chair->crown() != before); // the scalp takes the colour too
        chair->undo();
        QCOMPARE(chair->crown(), before);
    }
};
QTEST_MAIN(TouchTest)
#include "touch_test.moc"
