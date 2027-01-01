#pragma once
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <atomic>
#include "chair.h"
#include "mixer.h"

struct pw_thread_loop;
struct pw_stream;

// Says which sound belongs to what the chair does, and sends the mixer to the speakers through PipeWire.
// Without a sound server, or before open(), the game is the same and silent.
class Sounds : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
public:
    explicit Sounds(const QString &folder, QObject *parent = nullptr);
    ~Sounds() override;
    bool open();
    void follow(Chair *chair);
    bool muted() const { return muted_; }
    void setMuted(bool muted);
    Mixer &mixer() { return mixer_; }
    void render(int16_t *out, size_t frames) { mixer_.render(out, frames); }
    // Between visitors: everything of the last one falls silent, the door bell rings, somebody walks.
    Q_INVOKABLE void hush() { mixer_.stopAll(true); }
    Q_INVOKABLE void bell();
    Q_INVOKABLE void step();
    void say(std::vector<int16_t> sentence) { // a visitor's own words
        wake();
        mixer_.say(std::move(sentence));
    }
    void lost() { lost_ = true; } // the sound server went away; PipeWire says so on its own thread

signals:
    void mutedChanged();

private:
    void used(const QString &tool, bool first, int strands, qreal moved);
    void stopped(const QString &tool, bool cancelled);
    void wake(); // the stream runs only while there is something to hear
    bool connectStream(); // with the loop locked, or not yet running

    Mixer mixer_;
    QElapsedTimer since_, changed_; // the last short sound of a stroke; the last time that hair grew
    QTimer rest_;
    int quiet_ = 0;
    qreal swept_ = 0; // the way the brush has gone since its last swish
    bool muted_ = false, running_ = false;
    std::atomic<bool> lost_ = false;
    QElapsedTimer tried_; // the last attempt to get a lost stream back
    pw_thread_loop *loop_ = nullptr;
    pw_stream *stream_ = nullptr;
};
