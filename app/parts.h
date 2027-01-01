#pragma once
#include <QImageReader>
#include <QQuickImageProvider>

// "image://part/W,H,X,Y,CW,CH/path": the drawing at W by H pixels, and of that only the rectangle at X, Y.
class Parts : public QQuickImageProvider {
public:
    Parts() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &) override {
        const qsizetype slash = id.indexOf('/');
        const QStringList n = id.left(slash).split(',');
        if (slash < 0 || n.size() != 6)
            return {};
        QImageReader reader(id.mid(slash)); // the path keeps its leading slash
        reader.setScaledSize({n[0].toInt(), n[1].toInt()});
        reader.setScaledClipRect({n[2].toInt(), n[3].toInt(), n[4].toInt(), n[5].toInt()});
        const QImage image = reader.read();
        if (size)
            *size = image.size();
        return image;
    }
};
