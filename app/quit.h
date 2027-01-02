#pragma once
// SIGTERM and SIGINT end the program as a closed window does, so that nothing half saved is lost.
#include <QCoreApplication>
#include <QSocketNotifier>
#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

inline void quitOnSignal(QCoreApplication *app) {
    static int pair[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair) != 0)
        return;
    auto *heard = new QSocketNotifier(pair[1], QSocketNotifier::Read, app);
    QObject::connect(heard, &QSocketNotifier::activated, app, [heard] {
        heard->setEnabled(false);
        QCoreApplication::quit();
    });
    struct sigaction a {};
    a.sa_handler = [](int) { const char one = 1; [[maybe_unused]] const auto n = write(pair[0], &one, 1); };
    a.sa_flags = SA_RESTART | SA_RESETHAND; // a second one ends at once
    sigaction(SIGTERM, &a, nullptr);
    sigaction(SIGINT, &a, nullptr);
}
