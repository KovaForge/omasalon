#pragma once
#include <QQuick3DGeometry>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// A sculpted part, read from a .mesh file of data/models. The format is in sculpt/README.md.
class Shape : public QQuick3DGeometry {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY changed)
    Q_PROPERTY(QStringList targets READ targets NOTIFY changed) // the names of its other forms, in their order
    // Only the triangles in the colour of the first point: of room-shelf, the board without what stands on it.
    Q_PROPERTY(bool plank READ plank WRITE setPlank NOTIFY changed)
public:
    explicit Shape(QQuick3DObject *parent = nullptr) : QQuick3DGeometry(parent) {}
    QUrl source() const { return source_; }
    void setSource(const QUrl &source);
    QStringList targets() const { return targets_; }
    bool plank() const { return plank_; }
    void setPlank(bool plank);
signals:
    void changed();
private:
    void load();
    QUrl source_;
    bool plank_ = false;
    QStringList targets_;
};

// The parts that a folder of data/models lists in its model.json, each with the address of its mesh as "file".
class Models : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    Q_INVOKABLE static QVariantList parts(const QUrl &folder);
};
