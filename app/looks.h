#pragma once
// The looks that the child made, one small file for each visitor. A visitor whose hair is as on the first day has
// no file. Nothing here can stop the game: a file that cannot be read or written means the first hairstyle.
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QThreadPool>
#include <QtEndian>
#include <cstring>
#include "salon.h"

class Looks {
public:
    explicit Looks(const QString &folder) : folder_(folder) { writer_.setMaxThreadCount(1); } // one after another

    // False if there is nothing saved for this hair. `hair` tells one set of strands from another.
    bool load(const QString &visitor, const QByteArray &hair, unsigned strands, salon_Look &out) {
        writer_.waitForDone();
        QFile f(path(visitor));
        const QByteArray head = header(hair);
        if (!f.open(QIODevice::ReadOnly) || f.read(head.size()) != head)
            return false;
        const QByteArray packed = f.read(sizeof(salon_Look) + 1024);
        const size_t lengths = strands * sizeof out.length[0], styles = strands * 16 * sizeof out.style[0];
        // qUncompress() gets memory for what the first four bytes claim: they are looked at first.
        if (packed.size() < 4 || qFromBigEndian<quint32>(packed.constData()) != lengths + styles)
            return false;
        const QByteArray raw = qUncompress(packed);
        if (size_t(raw.size()) != lengths + styles)
            return false;
        std::memcpy(out.length, raw.constData(), lengths);
        std::memcpy(out.style, raw.constData() + lengths, styles);
        return true;
    }

    // Copies what it needs and returns at once: the window's thread does not wait for the disk.
    void save(const QString &visitor, const QByteArray &hair, unsigned strands, const salon_Look &look) {
        QByteArray raw(reinterpret_cast<const char *>(look.length), strands * sizeof look.length[0]);
        raw.append(reinterpret_cast<const char *>(look.style), strands * 16 * sizeof look.style[0]);
        writer_.start([folder = folder_, file = path(visitor), head = header(hair), raw] {
            QDir().mkpath(folder);
            QSaveFile s(file); // a new file, flushed, then renamed over the old one
            const QByteArray bytes = head + qCompress(raw, 1);
            if (!s.open(QIODevice::WriteOnly) || s.write(bytes) != bytes.size() || !s.commit())
                qInfo("the salon cannot keep this look: %s", qPrintable(s.errorString()));
        });
    }

    void forget(const QString &visitor) {
        writer_.start([file = path(visitor)] { QFile::remove(file); });
    }

    void wait() { writer_.waitForDone(); }

private:
    QString path(const QString &visitor) const { return folder_ + '/' + visitor; }
    static QByteArray header(const QByteArray &hair) { return "salon-look 1\n" + hair.toHex() + '\n'; }
    QString folder_;
    QThreadPool writer_;
};
