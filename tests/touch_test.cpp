// What a finger may do to the game: one works, a second one and a touch that the system takes away change nothing.
#include <QJsonDocument>
#include <QFile>
#include <QFileInfo>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "chair.h"
#include "turns.h"
#include "writer.h"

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
    // What the window draws of the hair, and whether any of it shows past the body from where the eye is. A row of a
    // strand has two edges and a middle; the shader sets the edges across the view, narrower at the tip.
    struct Drawn {
        std::vector<char> shows, deep; // for each row: some of it in plain view; all of it well hidden
        std::vector<QVector3D> colour;
    };
    Drawn drawn() const {
        const Core &core = chair->core();
        std::vector<salon_Vertex> v(core.vertices(false));
        core.mesh(false, v.data(), v.size());
        const double yaw = qDegreesToRadians(chair->yaw()), c = std::cos(yaw), s = std::sin(yaw);
        const QVector3D at = chair->eye(), eye(at.x() * c - at.z() * s, at.y(), at.x() * s + at.z() * c);
        const salon_Body bodies[] = {core.state().head, core.state().neck, core.state().shoulders};
        auto hidden = [&](QVector3D p, float size) {
            for (const salon_Body &b : bodies) {
                const QVector3D r(b.rx * size, b.ry * size, b.rz * size), o = (p - QVector3D(b.x, b.y, b.z)) / r, d = (eye - p) / r;
                const float t = std::clamp(-QVector3D::dotProduct(o, d) / d.lengthSquared(), 0.f, 1.f);
                if ((o + d * t).length() < 1)
                    return true;
            }
            return false;
        };
        Drawn out;
        for (size_t i = 0; i + 1 < v.size(); i += 2) {
            const QVector3D p(v[i].x, v[i].y, v[i].z), along(v[i].tx, v[i].ty, v[i].tz);
            const float t = std::clamp((v[i].along - 0.82f) / 0.18f, 0.f, 1.f);
            const float half = std::abs(v[i].side) * (1 - 0.92f * t * t * (3 - 2 * t));
            const QVector3D across = QVector3D::crossProduct(along, (eye - p).normalized()).normalized() * half;
            // A millimetre or two at the edge is not to be seen: half of the way out is what counts.
            out.shows.push_back(half > 0.5f && (!hidden(p, 1) || !hidden(p + across * 0.5f, 1) || !hidden(p - across * 0.5f, 1)));
            out.deep.push_back(hidden(p, 0.75f) && hidden(p + across, 0.75f) && hidden(p - across, 0.75f));
            out.colour.push_back(QVector3D(v[i].r, v[i].g, v[i].b));
        }
        return out;
    }
    // Strokes that begin on the face and fan out to every place round it. A brush works as the finger lifts.
    void allOver(const char *tool, int times) {
        chair->setTool(tool);
        for (int n = 0; n < times; n++)
            for (int y = -290; y <= 360; y += 20)
                for (int x = -300; x <= 300; x += 20) {
                    chair->press({0, 0});
                    chair->drag({double(x), double(y)});
                    chair->release(false);
                }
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
    // Every tool, on everybody, from the front, both sides and the back: whatever of the hair shows is reached, and
    // what is well out of sight behind the body stays as it was.
    void everythingThatShowsTakesTheTools_data() {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("yaw");
        for (const char *name : {"nell", "juno", "kofi", "ada", "sami", "ruth"})
            for (const int yaw : {0, 90, -90, 180})
                QTest::addRow("%s %d", name, yaw) << QString(name) << yaw;
    }
    void everythingThatShowsTakesTheTools() {
        QFETCH(QString, name);
        QFETCH(int, yaw);
        auto read = [](const QString &path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
        };
        const QString folder = QFileInfo(VISITOR).path() + "/" + name;
        QVariantMap who = read(folder + ".json");
        who["hair"] = read(folder + "/hair3d.json");
        for (const QString tool : {"colour", "curl", "straighten", "brush", "cut"}) {
            chair->setCharacter(who);
            chair->setYaw(yaw);
            chair->setProperty("colour", QColor("#00ff00"));
            const Drawn before = drawn();
            const salon_State was = chair->core().state();
            allOver(qPrintable(tool), tool == "colour" ? 3 : 1);
            QCOMPARE(chair->yaw(), yaw);
            const Drawn after = drawn();
            const salon_State &now = chair->core().state();
            int missed = 0, reached = 0;
            for (unsigned i = 0; i < now.strands; i++) {
                bool shows = false, beyond = false, deep = true; // beyond: past what is left of any cut
                for (size_t r = i * Core::Rows; r < (i + 1) * Core::Rows; r++) {
                    shows |= before.shows[r];
                    beyond |= before.shows[r] && (r - i * Core::Rows) * was.look.length[i] / (Core::Rows - 1) > 1;
                    deep &= bool(before.deep[r]);
                    if (tool == "colour" && before.shows[r])
                        missed += (after.colour[r] - before.colour[r]).length() < 0.15f;
                }
                bool changed = now.look.length[i] != was.look.length[i], open = false; // open: could still change
                for (unsigned k = i * 16; k < i * 16 + 16; k++) {
                    const salon_Style &a = was.look.style[k], &b = now.look.style[k];
                    changed |= a.colour != b.colour || a.curl != b.curl || a.tidy != b.tidy;
                    open |= tool == "curl" ? a.curl < 1 : tool == "straighten" ? a.curl > 0 : tool == "brush";
                }
                if (tool == "cut" ? beyond : shows && open)
                    missed += !changed;
                if (deep)
                    reached += changed;
            }
            QVERIFY2(!missed && !reached, qPrintable(QString("%1: %2 missed, %3 reached out of sight").arg(tool).arg(missed).arg(reached)));
        }
    }
    // Two cuts across the forehead take the fringe and the sides. What hangs down the back, out of sight, stays.
    void aCutAcrossTheFrontLeavesTheBack() {
        const salon_State was = chair->core().state();
        const float before = total();
        chair->setTool("cut");
        for (const double y : {-97.0, -85.0}) {
            chair->press({-77, y});
            chair->drag({186, y});
            chair->release(false);
        }
        QVERIFY(total() < before * 0.8f);
        int back = 0, taken = 0;
        for (unsigned i = 0; i < was.strands; i++) {
            const salon_Point &tip = was.point[i * 16 + int(was.look.length[i])];
            if (tip.z < -60 && std::abs(tip.x) < 60 && was.point[i * 16].z < 0) { // rooted behind the crown too
                back++;
                taken += chair->core().state().look.length[i] < was.look.length[i];
            }
        }
        QVERIFY2(back > 10 && !taken, qPrintable(QString("%1 of %2 strands down the back were cut").arg(taken).arg(back)));
    }
    // A stroke that starts a finger's width outside the hair is for the tool; far outside, it turns the head.
    void theEdgeOfTheHairIsForTheToolOnEverybody() {
        auto read = [](const QString &path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).toVariant().toMap() : QVariantMap();
        };
        for (const QString &name : visitorOrder()) {
            const QString who = QStringLiteral(VISITOR "/../") + name;
            QVariantMap person = read(who + ".json");
            person["hair"] = read(who + "/hair3d.json");
            chair->setCharacter(person);
            for (const double yaw : {0.0, 60.0, -90.0, 180.0}) {
                chair->setYaw(yaw);
                const salon_State &s = chair->core().state();
                const double c = std::cos(qDegreesToRadians(yaw)), n = std::sin(qDegreesToRadians(yaw));
                const QVector3D e = chair->eye();
                QList<QPointF> hair; // in window points
                for (unsigned i = 0; i < s.strands; i++)
                    for (int k = 0; k < 16 && k <= s.look.length[i]; k++) {
                        const salon_Point &q = s.point[i * 16 + k];
                        const double x = q.x * c + q.z * n, z = -q.x * n + q.z * c, t = e.z() / (e.z() - z);
                        hair << QPointF(390 + 1.29 * (e.x() + (x - e.x()) * t), 242 - 1.29 * (e.y() + (q.y - e.y()) * t));
                    }
                double top = 1e9, bottom = -1e9;
                for (const QPointF &p : hair) {
                    top = std::min(top, p.y()); bottom = std::max(bottom, p.y());
                }
                auto starts = [&](QPointF at) { // whether a finger put down there works with the tool
                    QTest::touchEvent(&w, screen).press(1, at.toPoint());
                    const bool busy = chair->busy();
                    QTest::touchEvent(&w, screen).release(1, at.toPoint());
                    return busy;
                };
                const auto where = [&](QPointF at) {
                    return qPrintable(QString("%1 turned %2 at %3 %4").arg(name).arg(yaw).arg(at.x()).arg(at.y()));
                };
                for (double y = std::max(top + 10, 10.0); y < std::min(bottom, 780.0); y += 30) {
                    double left = 1e9, right = -1e9;
                    for (const QPointF &p : hair)
                        if (std::abs(p.y() - y) < 15) { left = std::min(left, p.x()); right = std::max(right, p.x()); }
                    if (left > right)
                        continue;
                    for (const QPointF at : {QPointF(left - 40, y), QPointF(right + 40, y)})
                        QVERIFY2(starts(at), where(at));
                }
                // And there is room to turn on both sides, level with the face.
                double near = 1e9, far = -1e9; // how far the hair reaches at the height of the face
                for (const QPointF &p : hair)
                    if (std::abs(p.y() - 242) < 70) { near = std::min(near, p.x()); far = std::max(far, p.x()); }
                const double head = 1.29 * std::hypot(s.head.rx * c, s.head.rz * n); // half the turned head
                for (const QPointF at : {QPointF(std::min(near, 390 - head) - 70, 242), QPointF(std::max(far, 390 + head) + 70, 242)}) {
                    QVERIFY2(at.x() > 0 && at.x() < 665, where(at)); // short of the jars and tools
                    QVERIFY2(!starts(at), where(at));
                }
                chair->undo();
            }
        }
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
    void theTouchLineReadsAsTheSpecShowsIt() {
        QCOMPARE(TouchLog::line({}), QString());
        std::vector<float> t;
        for (int i = 20; i > 0; i--) t.push_back(float(i));
        QCOMPARE(TouchLog::line(t), "touch: 20 reactions, 10.0/19.0 ms, worst 20.0 ms\n");
    }
    // By hand, without a window on the screen: when a picture is prepared and handed over is then up to the test.
    void anEventTooLateForAPictureWaitsForTheNext() {
        QQuickWindow unseen;
        TouchLog log(&unseen);
        auto arrive = [&](int finger) {
            QTouchEvent e(QEvent::TouchUpdate, screen, Qt::NoModifier, {QEventPoint(finger, QEventPoint::Updated, {}, {})});
            log.eventFilter(&unseen, &e);
        };
        arrive(1);
        log.changed(1, QEventPoint::Updated);
        arrive(1);
        log.changed(1, QEventPoint::Updated);
        log.prepared(); // both moves are in this picture, and each is counted
        arrive(1);
        log.changed(1, QEventPoint::Updated); // too late for it
        log.shown();
        QVERIFY(log.line().startsWith("touch: 2 reactions,"));
        QCOMPARE(log.line(), QString()); // told once
        log.prepared();
        log.shown();
        QVERIFY(log.line().startsWith("touch: 1 reactions,"));
        arrive(1);
        log.prepared(); // nobody said that it changed anything
        log.changed(1, QEventPoint::Updated);
        log.prepared();
        log.shown();
        QCOMPARE(log.line(), QString());
    }
    void everyLineIsWrittenInOrderBeforeTheGameEnds() {
        QTemporaryDir dir;
        const QByteArray path = QFile::encodeName(dir.filePath("log"));
        std::FILE *to = std::fopen(path.constData(), "w");
        QVERIFY(to);
        QByteArray all;
        {
            Writer out(to);
            for (int i = 0; i < 5000; i++) {
                const QByteArray line = "line " + QByteArray::number(i) + "\n";
                out.write(line);
                all += line;
            }
        }
        std::fclose(to);
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), all);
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
