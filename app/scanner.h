#pragma once
// The camera, for as long as a grown-up scans the key. Frames are looked at and shown, never kept.
#include <QImage>
#include <QPainter>
#include <QQuickPaintedItem>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <atomic>
#include <memory>

// How a camera sits, as its driver says: which way it looks (V4L2_CID_CAMERA_ORIENTATION; Unknown where it does not
// say) and V4L2_CID_CAMERA_SENSOR_ROTATION.
struct CameraMount {
    enum Facing { Front, Back, Unknown };
    Facing facing = Unknown;
    int rotation = 0;
};

// Draws a camera's picture upright and whole in the middle of `item`, with the screen turned by `transform` degrees
// (the Wayland output transform): turned by what the driver reports, and as in a mirror unless the camera looks away
// from the person.
void drawCamera(QPainter *painter, const QSizeF &item, const QImage &seen, CameraMount camera, int transform);

// Shows what the camera sees, as a mirror does (not a back camera's), while `scanning` is true. found() is the text of a code that
// can be a key. The text goes to C++ only as far as the voice takes it.
class Scanner : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool scanning READ scanning WRITE setScanning NOTIFY scanningChanged)
    Q_PROPERTY(QString trouble READ trouble NOTIFY troubleChanged) // "" while all is well
public:
    explicit Scanner(QQuickItem *parent = nullptr);
    ~Scanner() override;
    bool scanning() const { return scanning_; }
    void setScanning(bool scanning);
    QString trouble() const { return trouble_; }
    void paint(QPainter *painter) override;

signals:
    void scanningChanged();
    void troubleChanged();
    void found(const QString &key);

private:
    void stop();
    std::unique_ptr<QThread> thread_;
    std::atomic<bool> stop_{false};
    bool scanning_ = false;
    QString trouble_;
    QImage seen_;
    CameraMount camera_;
    int transform_ = 0; // what the screen is turned by
};
