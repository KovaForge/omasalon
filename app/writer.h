#pragma once
// Writes the lines of --stats on a thread of its own: a slow disk or pipe must not hold up the window.
#include <QByteArray>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>

class Writer {
public:
    explicit Writer(std::FILE *to = stdout) : to_(to), thread_([this] { run(); }) {}
    ~Writer() { // everything written so far goes out first
        {
            const std::lock_guard lock(mutex_);
            done_ = true;
        }
        more_.notify_one();
        thread_.join();
    }
    void write(const QByteArray &text) {
        {
            const std::lock_guard lock(mutex_);
            waiting_ += text;
        }
        more_.notify_one();
    }

private:
    void run() {
        std::unique_lock lock(mutex_);
        for (;;) {
            more_.wait(lock, [this] { return done_ || !waiting_.isEmpty(); });
            if (waiting_.isEmpty())
                return;
            QByteArray text;
            text.swap(waiting_);
            lock.unlock();
            std::fwrite(text.constData(), 1, size_t(text.size()), to_);
            std::fflush(to_);
            lock.lock();
        }
    }
    std::FILE *to_;
    std::mutex mutex_;
    std::condition_variable more_;
    QByteArray waiting_;
    bool done_ = false;
    std::thread thread_; // last, so that it starts when the rest is there
};
