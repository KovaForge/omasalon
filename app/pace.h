#pragma once
#include <QCoreApplication>
#include <QQuickWindow>
#include <QTimer>
#include <algorithm>
#include <chrono>

// Holds a window at thirty pictures a second, whoever asks for one: the chair, the eyes that follow the tool and the
// tool itself. A request for the next picture that comes too early is held back and handed on when it is due. The
// window's own thread never waits, so the finger is still heard at once.
class Pace : public QObject {
public:
    explicit Pace(QQuickWindow *window) : QObject(window), window_(window) {
        due_.setSingleShot(true);
        due_.setTimerType(Qt::PreciseTimer);
        connect(&due_, &QTimer::timeout, this, [this] {
            handOn_ = true;
            QEvent request(QEvent::UpdateRequest);
            QCoreApplication::sendEvent(window_, &request);
            handOn_ = false;
        });
        window->installEventFilter(this);
    }
    bool eventFilter(QObject *, QEvent *event) override {
        using namespace std::chrono;
        if (event->type() != QEvent::UpdateRequest)
            return false;
        const auto now = steady_clock::now();
        const auto early = next_ - milliseconds(4); // the picture takes a moment to reach the screen
        if (!handOn_ && now < early) {
            if (!due_.isActive())
                due_.start(ceil<milliseconds>(early - now));
            return true;
        }
        due_.stop();
        next_ = std::max(next_ + microseconds(33333), now);
        return false;
    }

private:
    QQuickWindow *window_;
    QTimer due_;
    bool handOn_ = false;
    std::chrono::steady_clock::time_point next_;
};
