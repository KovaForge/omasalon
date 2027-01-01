#pragma once
// Who sits down at a normal start. The salon remembers only who sat last, as a name in one small file.
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringList>

// Everybody comes before anybody comes back, and nobody follows someone with the same hair type
// (docs/SPEC.md, Visitors): curls, a straight bob, puffs, a short crop, a braid, a grey bun, then curls again.
inline const QStringList &visitorOrder() {
    static const QStringList order{"kofi", "juno", "nell", "sami", "ada", "ruth"};
    return order;
}

// Gives the visitor after the remembered one and remembers that one instead. A file that is missing,
// damaged or read-only gives the first visitor. Nothing here can stop the start.
inline QString takeSeat(const QString &path) {
    QString last;
    QFile f(path);
    // Opened for writing too: a place that cannot be moved on is not followed.
    if (f.open(QIODevice::ReadWrite | QIODevice::ExistingOnly))
        last = QString::fromUtf8(f.read(64)).trimmed();
    f.close();
    const QString who = visitorOrder().at((visitorOrder().indexOf(last) + 1) % visitorOrder().size());
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile s(path);
    if (!s.open(QIODevice::WriteOnly) || s.write(who.toUtf8() + '\n') < 0 || !s.commit())
        qInfo("the salon cannot remember who was here: %s", qPrintable(s.errorString()));
    return who;
}
