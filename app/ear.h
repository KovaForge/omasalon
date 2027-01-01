#pragma once
// The speech helper, omasalon-ear, as the game sees it: started with a fixed path and no shell, told in lines of
// text, and stopped while it loads whenever the device is hot or hair is being worked on.
#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <functional>
#include <memory>

class Ear : public QObject {
    Q_OBJECT
public:
    enum State { Off, Loading, Ready, Listening, Thinking }; // Thinking: the press has ended, the text is to come
    // Degrees: loading pauses above Hot until the chip is below Cool.
    static constexpr int Hot = 64, Cool = 56;

    explicit Ear(QString program, QObject *parent = nullptr);
    ~Ear() override;
    bool installed() const;
    State state() const { return state_; }
    bool failed() const { return failed_; } // it died: gone until the next visitor
    bool paused() const { return paused_; }

    void setWanted(bool wanted); // starts it, or ends it
    void again();                // somebody new sits down: one that died is tried again
    void setBusy(bool busy);     // hair is being worked on
    void start();                // the button is down
    void tapped();               // it was let go at once: the helper stops by itself
    void stop();
    void cancel();

    // The hottest sensor in degrees, or 0 where none can be read. The tests put their own here.
    std::function<int()> temperature;
    // How long after a stroke loading goes on, and how long a press may take before the helper is given up.
    int settle = 1000, patience = 15000;

signals:
    void changed();
    void level(int loudness);         // 0 to 9, ten times a second
    void heard(const QString &words); // what was said, unchecked
    void nothing();                   // nothing was understood, or the microphone gave no sound

private:
    void read();
    void line(const QByteArray &line);
    void watch(); // while it loads
    void ended();
    void set(State state);
    void send(const char *command);
    void signalIt(int what);

    QString program_;
    std::unique_ptr<QProcess> process_;
    State state_ = Off;
    bool failed_ = false, busy_ = false, hot_ = false, paused_ = false;
    int owed_ = 0; // presses whose "listening" is still to come: until then, what arrives is about an older one
    QElapsedTimer free_; // since the last stroke
    QTimer heat_, dog_;
};
