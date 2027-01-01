#pragma once
#include <QQuick3DGeometry>
#include <QUrl>
#include <QVector3D>
#include <QtQml/qqmlregistration.h>

// A sculpted part, read from a .mesh file of data/models. The format is in sculpt/README.md.
class Shape : public QQuick3DGeometry {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY changed)
    Q_PROPERTY(QStringList targets READ targets NOTIFY changed) // the names of its other forms, in their order
    // Only the triangles in the colour of the first point: of room-shelf, the board without what stands on it.
    Q_PROPERTY(bool plank READ plank WRITE setPlank NOTIFY changed)
    // Where a picture lies on the part: its width and height in the units of the model, and how far it is shifted
    // sideways, as a share of the width. It lies in x and y, or with `lying` in x and z. No width: no picture.
    Q_PROPERTY(QVector3D tile READ tile WRITE setTile NOTIFY changed)
    Q_PROPERTY(bool lying READ lying WRITE setLying NOTIFY changed)
public:
    explicit Shape(QQuick3DObject *parent = nullptr) : QQuick3DGeometry(parent) {}
    QUrl source() const { return source_; }
    void setSource(const QUrl &source);
    QStringList targets() const { return targets_; }
    bool plank() const { return plank_; }
    void setPlank(bool plank);
    QVector3D tile() const { return tile_; }
    void setTile(const QVector3D &tile);
    bool lying() const { return lying_; }
    void setLying(bool lying);
signals:
    void changed();
private:
    void load();
    QUrl source_;
    bool plank_ = false, lying_ = false;
    QVector3D tile_;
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
