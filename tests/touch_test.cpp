// What a finger may do to the game: one works, a second one and a touch that the system takes away change nothing.
#include <QJsonDocument>
#include <QFile>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "chair.h"
#include "turns.h"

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
        auto read = [](const QString &path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
        };
        QVariantMap who = read(VISITOR ".json");
        who["hair"] = read(VISITOR "/hair3d.json");
        QVERIFY(!who.value("name").toString().isEmpty());
        w.resize(1080, 810);
        chair = new Chair;
        chair->setParentItem(w.contentItem()); // after it exists, as QML does it: then it hears of the window
        chair->setSize(w.size());
        chair->setProperty("origin", QPointF(390, 242)); // where the landscape picture has them
        chair->setProperty("zoom", 1.29);
        chair->setCharacter(who);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
    }
    void cleanup() { delete chair; }

    void aFingerCuts() {
        const float before = total();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 320));
        QTest::touchEvent(&w, screen).move(1, QPoint(600, 320));
        QVERIFY(chair->busy());
        QTest::touchEvent(&w, screen).release(1, QPoint(600, 320));
        QVERIFY(!chair->busy());
        QVERIFY(total() < before);
        QVERIFY(chair->canUndo());
        chair->undo();
        QCOMPARE(total(), before);
    }
    void aSecondFingerChangesNothing() {
        QTest::touchEvent(&w, screen).press(1, QPoint(390, 300)); // on the chin, where there is no hair to cut
        const float before = total();
        QTest::touchEvent(&w, screen).stationary(1).press(2, QPoint(470, 320));
        QTest::touchEvent(&w, screen).stationary(1).move(2, QPoint(600, 320));
        QTest::touchEvent(&w, screen).stationary(1).release(2, QPoint(600, 320));
        QVERIFY(chair->busy());
        QCOMPARE(total(), before);
        QTest::touchEvent(&w, screen).release(1, QPoint(390, 300));
        QCOMPARE(total(), before);
    }
    void aDragBesideTheHeadTurnsItAndCutsNothing() {
        const float before = total();
        QTest::touchEvent(&w, screen).press(1, QPoint(900, 300));
        QVERIFY(!chair->busy());
        QTest::touchEvent(&w, screen).move(1, QPoint(780, 300));
        QTRY_COMPARE(chair->yaw(), -120 / 1.29 / 2); // half a degree for each point
        QTest::touchEvent(&w, screen).stationary(1).press(2, QPoint(470, 320)); // a second finger while turning
        QTest::touchEvent(&w, screen).stationary(1).move(2, QPoint(600, 320));
        QTest::touchEvent(&w, screen).stationary(1).release(2, QPoint(600, 320));
        QTest::touchEvent(&w, screen).release(1, QPoint(780, 300));
        QCOMPARE(total(), before);
        QVERIFY(!chair->canUndo());
        QTest::touchEvent(&w, screen).press(1, QPoint(900, 300)); // and on round to the other side
        QTest::touchEvent(&w, screen).move(1, QPoint(1060, 300));
        QTRY_COMPARE(chair->yaw(), 40 / 1.29 / 2);
        QTest::touchEvent(&w, screen).release(1, QPoint(1060, 300));
    }
    void aTouchThatIsTakenAwayLeavesNothing() {
        const float before = total();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 320));
        QTest::touchEvent(&w, screen).move(1, QPoint(600, 320));
        QTRY_VERIFY(total() < before); // a move reaches the window with the next picture
        QTouchEvent cancel(QEvent::TouchCancel, screen);
        QCoreApplication::sendEvent(&w, &cancel);
        QVERIFY(!chair->busy());
        QCOMPARE(total(), before);
        QVERIFY(!chair->canUndo());
    }
    void theChairSaysWhenTheHairHasComeToRest() { // what hangs on the hair is looked at again then
        QSignalSpy rested(chair, &Chair::rested);
        QTest::qWait(300);
        rested.clear();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 320));
        QTest::touchEvent(&w, screen).move(1, QPoint(600, 320));
        QTest::touchEvent(&w, screen).release(1, QPoint(600, 320));
        QTRY_VERIFY(!rested.isEmpty());
        QVERIFY(!chair->core().moving());
        rested.clear();
        chair->undo();
        QTRY_VERIFY(!rested.isEmpty());
        QVERIFY(!chair->core().moving());
    }
    void aCutCountsTheRightNumberOfTufts() { // also when the ring of pieces starts again
        int most = 0, wraps = 0;
        unsigned last = chair->core().state().next_piece;
        connect(chair, &Chair::used, this, [&](const QString &, bool, int strands) {
            most = std::max(most, strands);
            wraps += chair->core().state().next_piece < last;
            last = chair->core().state().next_piece;
        });
        for (int y = 120; y <= 360; y += 12) { // one thin slice after another, across the head
            chair->press(QPointF((290 - 390) / 1.29, (y - 242) / 1.29));
            QVERIFY(chair->busy()); // on the hair, not beside the head
            chair->drag(QPointF((630 - 390) / 1.29, (y - 242) / 1.29));
            chair->release(false);
        }
        QVERIFY(wraps > 0);
        QVERIFY(most > 0);
        QVERIFY2(most < 96, // the ring of pieces holds 96
                 qPrintable(QString::number(most)));
    }
    void oneStrokeOfPinkLooksPink() {
        const QColor pink("#e27d93");
        chair->setProperty("colour", pink);
        chair->setProperty("tool", "colour");
        auto near = [&] {
            int n = 0;
            for (unsigned i = 0; i < chair->core().state().strands * 16; i++) {
                const unsigned c = chair->core().state().look.style[i].colour;
                n += std::abs(int(c >> 16 & 0xff) - pink.red()) < 40 && std::abs(int(c >> 8 & 0xff) - pink.green()) < 40;
            }
            return n;
        };
        QCOMPARE(near(), 0);
        QTest::touchEvent(&w, screen).press(1, QPoint(330, 130));
        for (int x = 334; x <= 470; x += 4) { // one ordinary stroke of about half a second over the head
            QTest::qWait(16);
            QTest::touchEvent(&w, screen).move(1, QPoint(x, 130));
        }
        QTest::touchEvent(&w, screen).release(1, QPoint(470, 130));
        qInfo("points that look pink after one stroke: %d", near());
        QVERIFY(near() > 150);
    }
    void aBrushHeldStillGoesOnWorking() {
        chair->setProperty("colour", QColor("#4f9fd6"));
        chair->setProperty("tool", "colour");
        const unsigned before = blueness();
        QTest::touchEvent(&w, screen).press(1, QPoint(470, 120)); // on top of the head
        const unsigned first = blueness();
        QTRY_VERIFY(blueness() > first + 3000);
        QTest::touchEvent(&w, screen).release(1, QPoint(470, 120));
        chair->undo();
        QCOMPARE(blueness(), before);
    }
    void sevenStartsShowEverybodyAndThenTheFirst() {
        QTemporaryDir dir;
        const QString place = dir.filePath("state/last-visitor"); // neither the folder nor the file is there yet
        QStringList seen;
        for (int i = 0; i < 7; i++) seen << takeSeat(place);
        QCOMPARE(seen.mid(0, 6), visitorOrder());
        QCOMPARE(seen.at(6), seen.at(0));
        for (const QString &name : visitorOrder())
            QVERIFY(QFile::exists(QStringLiteral(VISITOR "/../") + name + ".json"));

        QFile f(place);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("\xff\x00nobody", 8);
        f.close();
        QCOMPARE(takeSeat(place), visitorOrder().at(0)); // damaged
        QCOMPARE(takeSeat(place), visitorOrder().at(1)); // and mended
        QVERIFY(f.setPermissions(QFile::ReadOwner));
        if (!f.open(QIODevice::ReadWrite)) // an administrator may write anyway
            QCOMPARE(takeSeat(place), visitorOrder().at(0));
        QCOMPARE(takeSeat("/dev/null/last-visitor"), visitorOrder().at(0)); // nowhere to keep it
    }
};
QTEST_MAIN(TouchTest)
#include "touch_test.moc"
