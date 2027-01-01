#pragma once
// The camera, for as long as a grown-up scans the key. Frames are looked at and shown, never kept.
#include <QImage>
#include <QQuickPaintedItem>
#include <QThread>
#include <QtQml/qqmlregistration.h>
#include <atomic>
#include <memory>

// Shows what the camera sees, as a mirror does, while `scanning` is true. found() is the text of a code that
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
};
