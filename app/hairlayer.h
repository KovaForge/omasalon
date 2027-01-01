#pragma once
#include <QPointer>
#include <QQuickItem>
#include "chair.h"

// Draws one layer of the hair: 0 behind the head, 1 in front of it, 2 cut hair that falls.
class HairLayer : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Chair *chair READ chair WRITE setChair NOTIFY changed)
    Q_PROPERTY(int depth MEMBER layer_ NOTIFY changed)
    Q_PROPERTY(qreal pixels MEMBER pixels_ NOTIFY changed) // device pixels for each stage point
public:
    explicit HairLayer(QQuickItem *parent = nullptr);
    ~HairLayer() override;
    Chair *chair() const { return chair_; }
    void setChair(Chair *s);

signals:
    void changed();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;

private:
    QSGNode *ribbons(QSGNode *old, size_t count);
    QSGNode *picture(QSGNode *old, size_t count);
    QPointer<Chair> chair_;
    int layer_ = 0;
    qreal pixels_ = 1;
};
