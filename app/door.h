#pragma once
// The salon's door: reads a visitor's files, and gives the next one in turn while the game runs.
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include "turns.h"

class Door : public QObject {
    Q_OBJECT
public:
    // `seat` is the file that remembers who sat last. Empty: the turns go on without being remembered,
    // for a named visitor and for self-play.
    Door(const QString &data, const QString &who, const QString &seat, QObject *parent = nullptr)
        : QObject(parent), data_(data), who_(who), seat_(seat) {}

    QString who() const { return who_; }
    // The visitor's description with the hair in it, and the folder of the drawings.
    Q_INVOKABLE QVariantMap visitor() const { return visitor(who_); }
    // Who comes after the one in the chair, so that their words can be fetched ahead.
    QString peek() const { return visitorOrder().at((visitorOrder().indexOf(who_) + 1) % visitorOrder().size()); }
    QVariantMap visitor(const QString &who) const {
        const QString folder = data_.absoluteFilePath("visitors/" + who);
        QVariantMap person = read(folder + ".json");
        person["hair"] = read(folder + "/hair3d.json");
        return {{"visitor", person}, {"folder", QUrl::fromLocalFile(folder)}};
    }
    Q_INVOKABLE QVariantMap next() {
        who_ = seat_.isEmpty() ? visitorOrder().at((visitorOrder().indexOf(who_) + 1) % visitorOrder().size())
                               : takeSeat(seat_);
        return visitor();
    }

    static QVariantMap read(const QString &path) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            qFatal("cannot read %s", qPrintable(path));
        QJsonParseError e;
        const auto d = QJsonDocument::fromJson(f.readAll(), &e);
        if (!d.isObject())
            qFatal("%s: %s", qPrintable(path), qPrintable(e.errorString()));
        return d.object().toVariantMap();
    }

private:
    QDir data_;
    QString who_, seat_;
};
