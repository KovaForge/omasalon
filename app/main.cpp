#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>
#include <sys/resource.h>
#include "chair.h"
#include "door.h"
#include <QInputDevice>
#include <QQuick3D>
#include "sounds.h"
#include "voice.h"
#include "steadyclock.h"
#include "wisher.h"

// The light setting is for a small touch computer: no edge smoothing, thirty pictures a second, half the corners
// in the hair and one soft shadow that does not move. OMASALON_LIGHT=0 or 1 chooses by hand.
static bool lightSetting() {
    const QByteArray chosen = qgetenv("OMASALON_LIGHT");
    if (!chosen.isEmpty())
        return chosen != "0";
    const auto devices = QInputDevice::devices();
    const bool touch = std::any_of(devices.begin(), devices.end(), [](const QInputDevice *d) {
        return d->type() == QInputDevice::DeviceType::TouchScreen;
    });
    QFile memory("/proc/meminfo");
    if (!touch || !memory.open(QIODevice::ReadOnly))
        return false;
    const QByteArray line = memory.readLine(); // MemTotal:  3012345 kB
    return line.simplified().split(' ').value(1).toLongLong() <= 4 * 1024 * 1024;
}

static int warnings = 0;
static QtMessageHandler before = nullptr;
static void count(QtMsgType type, const QMessageLogContext &c, const QString &m) {
    // Not what the desktop says about itself, and none of it the game's: its portal turns Qt away when the game is
    // not installed (qt.qpa.services), and the theme plugin qtengine finds no settings of its own.
    const bool desktops = !qstrcmp(c.category, "qt.qpa.services") || !qstrncmp(c.category, "qtengine.", 9);
    if (type != QtDebugMsg && type != QtInfoMsg && !desktops)
        warnings++;
    before(type, c, m);
}

// Only one salon is open. A second start brings the first one to the front and ends.
static bool alreadyOpen(const QString &name) {
    QLocalSocket s;
    s.connectToServer(name);
    if (!s.waitForConnected(300))
        return false;
    s.write(qgetenv("XDG_ACTIVATION_TOKEN") + '\n');
    s.waitForBytesWritten(300);
    return true;
}

static double cpuMs() {
    rusage r;
    getrusage(RUSAGE_SELF, &r);
    return (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1e3 + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1e3;
}

static QByteArray memory() {
    QFile f("/proc/self/status");
    if (f.open(QIODevice::ReadOnly))
        for (const QByteArray &l : f.readAll().split('\n'))
            if (l.startsWith("VmRSS:"))
                return QByteArray::number(l.mid(6).simplified().split(' ').first().toInt() / 1024);
    return "?";
}

// One line of figures, then it counts again from zero. docs/MEASURING.md explains them.
static void report(const char *what, Chair *s, QElapsedTimer &clock, double &cpu) {
    auto p = [](std::vector<float> &v, double q) {
        if (v.empty()) return 0.f;
        std::sort(v.begin(), v.end());
        return v[size_t((v.size() - 1) * q)];
    };
    auto &t = s->stats;
    const double ms = std::max<qint64>(clock.restart(), 1), now = cpuMs();
    std::printf("%s: %d pictures in %.1f s, %d steps, step %.2f/%.2f ms, mesh %.2f/%.2f ms, between pictures %.1f/%.1f ms, cpu %.1f %%, memory %s MB\n",
                what, t.pictures, ms / 1e3, t.steps, p(t.step, .5), p(t.step, .95), p(t.mesh, .5), p(t.mesh, .95), p(t.gap, .5), p(t.gap, .95), (now - cpu) / ms * 100, memory().constData());
    std::fflush(stdout);
    cpu = now;
    t = {};
}

int main(int argc, char **argv) {
    // Before any thread starts, so that all of them inherit it. OMASALON_STEADY=0 turns it off, for comparing.
    if (qgetenv("OMASALON_STEADY") != "0")
        steadyClock(600);
    QGuiApplication app(argc, argv);
    const bool light = lightSetting();
    if (!light)
        QSurfaceFormat::setDefaultFormat(QQuick3D::idealSurfaceFormat(4));
    app.setApplicationName("omasalon");
    app.setApplicationVersion(APP_VERSION);
    app.setDesktopFileName(APP_ID);

    QCommandLineParser args;
    args.addHelpOption();
    args.addVersionOption();
    args.addOptions({{"data", "Folder with looks and characters.", "folder", DATA_DIR},
                     {"window", "Open in a window instead of full screen."},
                     {"shape", "Window shape for --window and --demo: landscape or portrait.", "shape", "landscape"},
                     {"visitor", "Who sits in the chair: nell, juno, kofi, ada, sami or ruth. Without it, the next one in turn.", "name"},
                     {"wish", "What the visitor asks for, such as brush+#efcf6a. Without it, their own.", "wish"},
                     {"stats", "Print figures every five seconds."},
                     {"demo", "Play by itself for some seconds, print figures, and quit.", "seconds"},
                     {"rest", "With --demo: then rest for some seconds and print figures again.", "seconds", "0"},
                     {"full", "With --demo: full screen."},
                     {"sound", "With --demo: also make its sounds."},
                     {"shot", "With --demo: save a picture of the window.", "file"}});
    args.process(app);
    const bool demo = args.isSet("demo");

    const QString name = QStringLiteral(APP_ID) + (qEnvironmentVariableIsSet("XDG_RUNTIME_DIR") ? "" : "-" + qgetenv("USER"));
    QLocalServer door;
    if (!demo) {
        if (alreadyOpen(name))
            return 0;
        QLocalServer::removeServer(name); // left behind by a crash
        door.setSocketOptions(QLocalServer::UserAccessOption);
        if (!door.listen(name))
            qWarning("a second start will open a second window: %s", qPrintable(door.errorString()));
    }
    before = qInstallMessageHandler(count);

    const QDir data(args.value("data"));
    // Only a normal start moves the turn on: not one that names a visitor, and not self-play, which is always Kofi.
    const QString seat = args.isSet("visitor") || demo ? QString()
                                                       : QStandardPaths::writableLocation(QStandardPaths::StateLocation) + "/last-visitor";
    const QString who = args.isSet("visitor") ? args.value("visitor") : demo ? visitorOrder().first() : takeSeat(seat);
    const QString look = data.absoluteFilePath("looks/workshop");
    Door entrance(data.absolutePath(), who, seat);
    const QVariantMap first = entrance.visitor();
    Sounds sounds(data.absoluteFilePath("sounds"));
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"light", light}, {"look", Door::read(look + "/look.json")}, {"visitor", first.value("visitor")},
                                 {"lookFolder", QUrl::fromLocalFile(look)}, {"visitorFolder", first.value("folder")},
                                 {"door", QVariant::fromValue<QObject *>(&entrance)},
                                 {"sounds", QVariant::fromValue<QObject *>(&sounds)}});
    engine.loadFromModule("OmaSalon", "Main");
    auto *w = engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!w)
        return 1;
    // The light setting holds the whole window at thirty pictures a second, whoever asks for one: the chair, the
    // eyes that follow the tool and the tool itself. It waits in the thread that draws, after a picture is shown,
    // until shortly before the next one is due.
    if (light)
        QObject::connect(w, &QQuickWindow::frameSwapped, w, [next = std::chrono::steady_clock::time_point()]() mutable {
            using namespace std::chrono;
            next = std::max(next + microseconds(33333), steady_clock::now());
            std::this_thread::sleep_until(next - milliseconds(4));
        }, Qt::DirectConnection);
    auto *chair = w->property("chair").value<Chair *>();
    w->setTitle("OmaSalon");
    if (args.isSet("wish") && !w->property("wisher").value<Wisher *>()->ask(args.value("wish")))
        qWarning("that is no wish: %s", qPrintable(args.value("wish")));
    sounds.follow(chair);
    if ((!demo || args.isSet("sound")) && !sounds.open())
        qInfo("no sound server: the salon is silent");
    if (args.isSet("window") || (demo && !args.isSet("full"))) {
        w->resize(args.value("shape") == "portrait" ? QSize(810, 1080) : QSize(1080, 810));
        w->show();
    } else {
        w->showFullScreen(); // no size of our own: the compositor gives it
    }

    QObject::connect(&door, &QLocalServer::newConnection, w, [&] {
        QLocalSocket *s = door.nextPendingConnection();
        QObject::connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
        QObject::connect(s, &QLocalSocket::readyRead, w, [s, w] {
            const QByteArray token = s->readLine(512).trimmed();
            if (!token.isEmpty())
                qputenv("XDG_ACTIVATION_TOKEN", token);
            w->raise();
            w->requestActivate();
        });
    });

    // Voices need a key that a grown-up has given. Self-play never has them: it must not cost anything.
    std::unique_ptr<Voice> voice;
    // A stand-in that was named and is not accepted means that somebody is testing: then no voices at all,
    // rather than the real service with a real key.
    const QString stand = qEnvironmentVariable("OMASALON_VOICE_SERVICE");
    const QUrl service = Speaker::service(stand);
    if (!demo && (stand.isEmpty() || service.host() == "127.0.0.1")) {
        voice = std::make_unique<Voice>(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/voice",
                                        service,
                                        Door::read(data.absoluteFilePath("voices.json")));
        voice->follow(chair, w->property("wisher").value<Wisher *>(), &entrance, &sounds);
        w->setProperty("voice", QVariant::fromValue<QObject *>(voice.get()));
    }

    QElapsedTimer clock;
    clock.start();
    double cpu = cpuMs();
    QTimer every, play;
    if (args.isSet("stats")) {
        QObject::connect(&every, &QTimer::timeout, w, [&] { report("play", chair, clock, cpu); });
        every.start(5000);
    }
    if (demo) {
        // One cut, then a hand that moves through the hair in strokes, as a child would.
        const int seconds = std::clamp(args.value("demo").toInt(), 1, 600), rest = std::clamp(args.value("rest").toInt(), 0, 600);
        int n = 0;
        QObject::connect(&play, &QTimer::timeout, w, [&, n]() mutable {
            const int k = n++ % 90;
            // On the head: a drag that starts beside it would turn it and not work on the hair.
            const QPointF p(90 * std::cos(n * 0.05), 20 + 60 * std::sin(n * 0.031));
            if (k == 0) chair->press(p);
            else if (k < 70) chair->drag(p);
            else if (k == 70) chair->release(false);
        });
        QTimer::singleShot(700, w, [&] {
            chair->stats = {};
            clock.restart();
            cpu = cpuMs();
            chair->press({-100, -60});
            chair->drag({100, -60});
            chair->release(false);
            play.start(16);
        });
        QTimer::singleShot(700 + seconds * 1000, w, [&, rest] {
            play.stop();
            chair->release(false);
            report("demo", chair, clock, cpu);
            if (args.isSet("shot") && !w->grabWindow().save(args.value("shot")))
                qWarning("no picture was saved");
            auto done = [&] {
                if (!chair->core().canUndo() || chair->core().crashes())
                    qWarning("the demo did not play as it should");
                app.exit(warnings ? 1 : 0);
            };
            if (!rest)
                return done();
            QTimer::singleShot(8000, w, [&, rest, done] { // the last hair lands and everything stops first
                report("settle", chair, clock, cpu);
                QTimer::singleShot(rest * 1000, w, [&, done] { report("rest", chair, clock, cpu); done(); });
            });
        });
    }
    return app.exec();
}
