#pragma once
// With --stats: the time from a finger event to the picture that shows it. See docs/MEASURING.md.
#include <QElapsedTimer>
#include <QEventPoint>
#include <QMutex>
#include <QObject>
#include <QQuickWindow>
#include <QString>
#include <QTouchEvent>
#include <algorithm>
#include <vector>

// An event passes through three lists. It has arrived; whoever it reaches says that it changed something; and the
// next picture that is prepared takes it along. The time ends when that picture is handed to the screen.
class TouchLog : public QObject {
    Q_OBJECT
public:
    // The clock starts at the window, before Qt Quick: a finger that moves is held back there until the next
    // picture, and that wait counts. Without this object nothing is timed, connected or kept.
    explicit TouchLog(QQuickWindow *window) : QObject(window) {
        clock_.start();
        window->installEventFilter(this);
        // Both run on the drawing thread where there is one. While a picture is prepared, the window's thread waits.
        connect(window, &QQuickWindow::beforeSynchronizing, this, &TouchLog::prepared, Qt::DirectConnection);
        connect(window, &QQuickWindow::frameSwapped, this, &TouchLog::shown, Qt::DirectConnection);
    }

    bool eventFilter(QObject *, QEvent *e) override {
        if (e->type() == QEvent::TouchBegin || e->type() == QEvent::TouchUpdate || e->type() == QEvent::TouchEnd) {
            const qint64 now = clock_.nsecsElapsed();
            dropDelivered();
            // A press or lift is delivered at once. One that nobody has claimed by the next turn of the event loop
            // changed nothing, and must not be timed with a later change, of this finger or of the game's own.
            QMetaObject::invokeMethod(this, [this] { dropDelivered(); }, Qt::QueuedConnection);
            for (const QEventPoint &p : static_cast<QTouchEvent *>(e)->points())
                if (p.state() != QEventPoint::Stationary)
                    arrived_.push_back({now, p.id(), p.state()});
        }
        return false;
    }

    // The events of this finger, of this kind, changed the picture. A finger of -1 means any.
    void changed(int finger, QEventPoint::State state) {
        auto theirs = [&](const Event &e) { return e.state == state && (finger < 0 || e.finger == finger); };
        for (const Event &e : arrived_)
            if (theirs(e))
                changed_.push_back(e.at);
        std::erase_if(arrived_, theirs);
    }

    // While the chair handles a touch it names the finger itself.
    void ownFinger(bool on) { own_ = on; }

    // The next picture is being prepared: it takes what has changed so far. What nobody claimed changed nothing.
    void prepared() {
        inPicture_.insert(inPicture_.end(), changed_.begin(), changed_.end());
        changed_.clear();
        arrived_.clear();
    }
    // That picture has been handed over.
    void shown() {
        if (inPicture_.empty())
            return;
        const qint64 now = clock_.nsecsElapsed();
        const QMutexLocker lock(&mutex_);
        for (const qint64 at : inPicture_)
            times_.push_back((now - at) / 1e6f);
        inPicture_.clear();
    }

    // The line for what was timed since the last call, and nothing when no finger changed anything.
    QString line() {
        std::vector<float> t;
        {
            const QMutexLocker lock(&mutex_);
            t.swap(times_);
        }
        return line(std::move(t));
    }
    static QString line(std::vector<float> t) {
        if (t.empty())
            return {};
        std::sort(t.begin(), t.end());
        auto at = [&t](double q) { return t[size_t((t.size() - 1) * q)]; };
        return QString::asprintf("touch: %zu reactions, %.1f/%.1f ms, worst %.1f ms\n", t.size(), at(.5), at(.95), t.back());
    }

public slots:
    // A tile's tap did something: the finger was lifted and the game is another.
    void reacted() {
        if (!own_)
            changed(-1, QEventPoint::Released);
    }

private:
    struct Event { qint64 at; int finger; QEventPoint::State state; };
    // Only moves are held back by Qt Quick: they stay until the next picture is prepared.
    void dropDelivered() {
        std::erase_if(arrived_, [](const Event &e) { return e.state != QEventPoint::Updated; });
    }
    QElapsedTimer clock_;
    std::vector<Event> arrived_;
    std::vector<qint64> changed_, inPicture_;
    QMutex mutex_;
    std::vector<float> times_;
    bool own_ = false;
};
