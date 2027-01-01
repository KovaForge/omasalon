#include "ear.h"
#include <QDir>
#include <QFileInfo>
#include <signal.h>
#include <sys/prctl.h>

static int hottest() {
    int most = 0;
    const QDir thermal("/sys/class/thermal");
    for (const QString &zone : thermal.entryList({"thermal_zone*"}, QDir::Dirs)) {
        QFile f(thermal.filePath(zone + "/temp"));
        if (f.open(QIODevice::ReadOnly))
            most = std::max(most, f.readAll().trimmed().toInt() / 1000);
    }
    return most;
}

Ear::Ear(QString program, QObject *parent) : QObject(parent), temperature(hottest), program_(std::move(program)) {
    heat_.setInterval(Turn);
    piece_.setSingleShot(true);
    piece_.setInterval(Piece);
    dog_.setSingleShot(true);
    connect(&heat_, &QTimer::timeout, this, &Ear::watch);
    connect(&piece_, &QTimer::timeout, this, [this] {
        if (state_ == Loading)
            pause(true);
    });
    connect(&dog_, &QTimer::timeout, this, &Ear::ended);
}

Ear::~Ear() { setWanted(false); }

bool Ear::installed() const { return !program_.isEmpty() && QFileInfo(program_).isExecutable(); }

void Ear::set(State state) {
    if (state_ == state)
        return;
    state_ = state;
    if (state == Loading)
        heat_.start();
    else {
        heat_.stop();
        piece_.stop();
    }
    if (state != Listening && state != Thinking)
        dog_.stop();
    emit changed();
}

void Ear::setWanted(bool wanted) {
    if (!wanted) {
        if (process_) {
            process_->disconnect(this);
            process_->kill(); // also one that is stopped
            process_->waitForFinished(1000);
            process_.release()->deleteLater(); // this can be one of its own signals
        }
        paused_ = false;
        set(Off);
        return;
    }
    if (process_ || failed_ || !installed())
        return;
    process_ = std::make_unique<QProcess>();
    process_->setProgram(program_);
    process_->setStandardErrorFile(QProcess::nullDevice());
    // It can be stopped before its first line runs, and stopped it must not outlive the game either.
    process_->setChildProcessModifier([] { ::prctl(PR_SET_PDEATHSIG, SIGKILL); });
    connect(process_.get(), &QProcess::readyReadStandardOutput, this, &Ear::read);
    connect(process_.get(), &QProcess::finished, this, &Ear::ended, Qt::QueuedConnection);
    connect(process_.get(), &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            ended();
    }, Qt::QueuedConnection);
    connect(process_.get(), &QProcess::started, this, &Ear::watch);
    free_.invalidate();
    paused_ = false;
    owed_ = 0;
    set(Loading);
    process_->start();
}

void Ear::ended() {
    if (!process_)
        return;
    failed_ = true;
    setWanted(false);
    emit changed();
}

void Ear::again() {
    if (failed_) {
        failed_ = false;
        emit changed();
    }
}

void Ear::signalIt(int what) {
    if (process_ && process_->processId() > 0)
        ::kill(pid_t(process_->processId()), what);
}

void Ear::setBusy(bool busy) {
    if (busy_ == busy)
        return;
    busy_ = busy;
    if (!busy)
        free_.start();
    if (state_ == Loading)
        watch();
}

// Loading is the one hard moment: a short piece in each turn, and none while the chip is hot or hair is being drawn.
// Where no temperature can be read it loads straight through.
void Ear::watch() {
    if (state_ != Loading || !process_ || process_->processId() <= 0)
        return;
    const int degrees = temperature ? temperature() : 0;
    const bool rest = busy_ || degrees > Warm || (free_.isValid() && free_.elapsed() < settle);
    pause(rest);
    if (!rest && degrees > 0)
        piece_.start();
    else
        piece_.stop();
}

void Ear::pause(bool on) {
    if (on == paused_)
        return;
    paused_ = on;
    signalIt(on ? SIGSTOP : SIGCONT);
}

void Ear::send(const char *command) {
    if (process_)
        process_->write(QByteArray(command) + '\n');
}

void Ear::start() {
    if (state_ != Ready)
        return;
    set(Listening);
    dog_.start(patience);
    owed_++;
    send("hold");
}

void Ear::tapped() {
    if (state_ == Listening)
        send("tap");
}

void Ear::stop() {
    if (state_ != Listening)
        return;
    set(Thinking);
    send("stop");
}

void Ear::cancel() {
    if (state_ != Listening && state_ != Thinking)
        return;
    send("cancel");
    set(Ready);
}

void Ear::read() {
    while (process_ && process_->canReadLine()) {
        QByteArray got = process_->readLine(4096);
        line(got.trimmed());
        got.fill(0);
    }
}

void Ear::line(const QByteArray &line) {
    const bool open = (state_ == Listening || state_ == Thinking) && !owed_;
    if (line == "ready" && state_ == Loading) {
        if (paused_) // stopped after it had written this
            signalIt(SIGCONT);
        paused_ = false;
        set(Ready);
    } else if (line == "listening") {
        owed_ = std::max(owed_ - 1, 0);
    } else if (line.startsWith("level ") && open && state_ == Listening) {
        emit level(std::clamp(line.mid(6).toInt(), 0, 9));
    } else if (line.startsWith("text ") && open) {
        set(Ready);
        emit heard(QString::fromUtf8(line.mid(5)));
    } else if (line == "nothing" && open) {
        set(Ready);
        emit nothing();
    } else if (line.startsWith("error ")) {
        qInfo("the speech helper: %s", line.constData()); // a code, never words
        if (line == "error microphone" || line == "error file") {
            owed_ = std::max(owed_ - 1, 0);
            if (state_ == Listening || state_ == Thinking) {
                cancel(); // also a microphone that opens after all
                emit nothing();
            }
        } else {
            ended();
        }
    }
}
