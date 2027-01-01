#pragma once
#include <QQuick3DGeometry>
#include "chair.h"

// The ribbons of the hair, or of the cut hair, as the core writes them. The shader turns them to the camera.
class Hair : public QQuick3DGeometry {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Chair *chair READ chair WRITE setChair NOTIFY changed)
    Q_PROPERTY(bool light MEMBER light_ NOTIFY changed)   // half the corners along each strand
    Q_PROPERTY(bool pieces MEMBER pieces_ NOTIFY changed) // the cut hair instead of the hair on the head
public:
    explicit Hair(QQuick3DObject *parent = nullptr);
    Chair *chair() const { return chair_; }
    void setChair(Chair *chair);
signals:
    void changed();

private:
    void rebuild();
    QPointer<Chair> chair_;
    bool pieces_ = false, light_ = false;
    size_t count_ = 0;
    bool blank_ = false; // the cut hair that was last written was none at all
};
