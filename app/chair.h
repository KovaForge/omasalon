#pragma once
#include <QColor>
#include <QElapsedTimer>
#include <QPointF>
#include <QVector3D>
#include <QQuickItem>
#include <QVariantMap>
#include <vector>
#include "core.h"
#include "looks.h"
#include "touchlog.h"

// The chair: takes the finger, pen or mouse, runs the game clock and owns the core.
// Its coordinates are stage points with (0, 0) in the middle of the face, moved by `origin` and enlarged by `zoom`.
class Chair : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(qreal yaw READ yaw WRITE setYaw NOTIFY yawChanged) // how far the head is turned, in degrees
    Q_PROPERTY(QVector3D eye READ eye NOTIFY eyeChanged)          // where the camera stands, see docs/CORE_API.md
    Q_PROPERTY(qreal fov MEMBER Fov CONSTANT)
    Q_PROPERTY(QVariantMap character READ character WRITE setCharacter NOTIFY characterChanged)
    Q_PROPERTY(QPointF origin MEMBER origin_ NOTIFY originChanged)
    Q_PROPERTY(qreal zoom MEMBER zoom_ NOTIFY originChanged)
    Q_PROPERTY(QString tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QColor colour MEMBER colour_ NOTIFY toolChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)          // a tool is in use
    Q_PROPERTY(bool seated READ seated WRITE setSeated NOTIFY seatedChanged) // false while nobody may be touched
    Q_PROPERTY(QPointF at READ at NOTIFY atChanged)             // where the tool is, for the eyes
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY lookChanged)
    Q_PROPERTY(bool altered READ altered NOTIFY lookChanged) // there is something for a fresh start to take back
    Q_PROPERTY(qreal floor READ floor WRITE setFloor NOTIFY floorChanged) // from the face down, where cut hair lands
public:
    static constexpr qreal Fov = 22; // of the camera, up and down
    static constexpr qreal Finger = 56; // the margin round head and hair where a touch is for the tool, in window points
    qreal yaw() const { return yaw_; }
    void setYaw(qreal degrees);
    QVector3D eye() const;
    explicit Chair(QQuickItem *parent = nullptr);

    QVariantMap character() const { return character_; }
    void setCharacter(const QVariantMap &c);
    QString tool() const { return tool_; }
    void setTool(const QString &t);
    bool busy() const { return stroke_; }
    bool seated() const { return seated_; }
    void setSeated(bool seated);
    QPointF at() const { return at_; }
    bool canUndo() const { return core_.canUndo(); }
    const Core &core() const { return core_; }
    qreal floor() const { return floor_; }
    void setFloor(qreal y);

    bool altered() const { return altered_; }
    // Where the looks are kept from visit to visit. Without it, everybody arrives as on the first day.
    void keep(Looks *looks);
    Looks *looks() const { return looks_; }
    // Only with --stats: told about the finger events that change the picture.
    void timeTouches(QQuickWindow *window);
    TouchLog *timed() const { return log_; }

    Q_INVOKABLE void undo();
    // The visitor's first hairstyle again. Undo takes it back.
    Q_INVOKABLE void fresh();
    // Whether hair is still there, in the space of the head, for what is clipped to it.
    Q_INVOKABLE bool hairAt(qreal x, qreal y, qreal z) const;
    // The same three steps for a finger, a mouse and the demo. Points are stage points from the face.
    void press(QPointF p);
    void drag(QPointF p);
    void release(bool cancelled);

    // Counters for the measurements. See docs/MEASURING.md.
    struct Stats { int pictures = 0, steps = 0; std::vector<float> step, mesh, gap; } stats;

signals:
    void redraw(); // once for each picture in which the hair may have changed
    void yawChanged();
    void eyeChanged();
    void characterChanged();
    void originChanged();
    void toolChanged();
    void busyChanged();
    void seatedChanged();
    void atChanged();
    void lookChanged();
    void floorChanged();
    // What the sounds follow. `first` is the touch itself; `strands` is how many strands a cut took, 0 for
    // another tool that changed hair and -1 for one that changed none; `moved` is the way since the last time.
    void used(const QString &tool, bool first, int strands, qreal moved);
    void stopped(const QString &tool, bool cancelled);
    void undone();
    void rested(); // the hair has stopped moving: what hangs on it is looked at once more

protected:
    void itemChange(ItemChange change, const ItemChangeData &data) override;
    void geometryChange(const QRectF &now, const QRectF &was) override;
    void touchEvent(QTouchEvent *e) override;
    void touchUngrabEvent() override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseUngrabEvent() override;

private:
    void tick();
    void recall(); // puts on the look of the last visit
    void store();  // keeps the look of the last finished stroke
    void changed(); // the hair is another: says so
    void wake();
    void check(Core::Result r);
    void use(bool first = false); // the tool does its work from where it last did it to where it is now
    salon_Reach reach(QPointF from, QPointF to, float radius) const;
    bool beside(QPointF p) const; // neither on the head nor near hair: a drag there turns the head
    qreal yaw_ = 0, turnFrom_ = 0, turnAt_ = 0;
    bool turning_ = false;

    Core core_;
    Looks *looks_ = nullptr;
    TouchLog *log_ = nullptr;
    QByteArray hair_; // tells this hair from another, so that an old file is not put on new strands
    bool altered_ = false;
    QVariantMap character_;
    QPointF point(const QPointF &item) const { return (item - origin_) / zoom_; }
    QPointF origin_, at_, stepped_, used_;
    qreal floor_ = 0; // 0 until the window says; the character file has its own
    qreal zoom_ = 1;
    QString tool_ = QStringLiteral("cut");
    QColor colour_ = Qt::black;
    bool stroke_ = false, seated_ = true;
    int finger_ = -1;
    double late_ = 0; // seconds that the clock still owes the simulation
    QElapsedTimer clock_;
    QMetaObject::Connection frames_;
};
