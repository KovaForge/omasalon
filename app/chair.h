#pragma once
#include <QColor>
#include <QElapsedTimer>
#include <QPointF>
#include <QQuickItem>
#include <QVariantMap>
#include <vector>
#include "core.h"

// The chair: takes the finger, pen or mouse, runs the game clock and owns the core.
// Its coordinates are stage points with (0, 0) in the middle of the face, moved by `origin` and enlarged by `zoom`.
class Chair : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantMap character READ character WRITE setCharacter NOTIFY characterChanged)
    Q_PROPERTY(QPointF origin MEMBER origin_ NOTIFY originChanged)
    Q_PROPERTY(qreal zoom MEMBER zoom_ NOTIFY originChanged)
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QColor colour MEMBER colour_ NOTIFY toolChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)          // a tool is in use
    Q_PROPERTY(QPointF at READ at NOTIFY atChanged)             // where the tool is, for the eyes
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY lookChanged)
public:
    explicit Chair(QQuickItem *parent = nullptr);

    QVariantMap character() const { return character_; }
    void setCharacter(const QVariantMap &c);
    QString tool() const { return tool_; }
    void setTool(const QString &t);
    bool busy() const { return stroke_; }
    QPointF at() const { return at_; }
    bool canUndo() const { return core_.canUndo(); }
    const Core &core() const { return core_; }

    Q_INVOKABLE void undo();
    // The same three steps for a finger, a mouse and the demo. Points are stage points from the face.
    void press(QPointF p);
    void drag(QPointF p);
    void release(bool cancelled);

    void addLayer(QQuickItem *layer) { layers_.append(layer); }
    void removeLayer(QQuickItem *layer) { layers_.removeAll(layer); }

    // Counters for the measurements. See docs/MEASURING.md.
    struct Stats { int pictures = 0, steps = 0; std::vector<float> step, mesh, gap; } stats;

signals:
    void characterChanged();
    void originChanged();
    void toolChanged();
    void busyChanged();
    void atChanged();
    void lookChanged();
    void applied(const QString &tool); // the tool changed hair: the place to start its sound

protected:
    void itemChange(ItemChange change, const ItemChangeData &data) override;
    void touchEvent(QTouchEvent *e) override;
    void touchUngrabEvent() override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseUngrabEvent() override;

private:
    void tick();
    void wake();
    void check(Core::Result r);

    Core core_;
    QVariantMap character_;
    QPointF point(const QPointF &item) const { return (item - origin_) / zoom_; }
    QPointF origin_, at_, stepped_;
    qreal zoom_ = 1;
    QString tool_ = QStringLiteral("cut");
    QColor colour_ = Qt::black;
    bool stroke_ = false;
    int finger_ = -1;
    double late_ = 0; // seconds that the clock still owes the simulation
    QElapsedTimer clock_;
    QList<QQuickItem *> layers_;
    QMetaObject::Connection frames_;
};
