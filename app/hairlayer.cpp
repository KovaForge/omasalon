#include "hairlayer.h"
#include <QPainter>
#include <QQuickWindow>
#include <QSGGeometryNode>
#include <QSGRendererInterface>
#include <QSGSimpleTextureNode>
#include <QSGVertexColorMaterial>

static_assert(sizeof(salon_Vertex) == sizeof(QSGGeometry::ColoredPoint2D));

HairLayer::HairLayer(QQuickItem *parent) : QQuickItem(parent) {
    setFlag(ItemHasContents);
    connect(this, &HairLayer::changed, this, &QQuickItem::update);
}

HairLayer::~HairLayer() {
    if (chair_)
        chair_->removeLayer(this);
}

void HairLayer::setChair(Chair *s) {
    if (chair_ == s)
        return;
    if (chair_)
        chair_->removeLayer(this);
    chair_ = s;
    if (s)
        s->addLayer(this);
    emit changed();
}

// The drawing thread runs this while the window's thread waits, so reading the core is safe.
QSGNode *HairLayer::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    const size_t count = chair_ ? chair_->core().vertices(layer_) : 0;
    if (count == 0 || pixels_ <= 0) {
        delete old;
        return nullptr;
    }
    QElapsedTimer t;
    t.start();
    const bool software = window()->rendererInterface()->graphicsApi() == QSGRendererInterface::Software;
    QSGNode *n = software ? picture(old, count) : ribbons(old, count);
    chair_->stats.mesh.push_back(t.nsecsElapsed() / 1e6f);
    if (layer_ == 1)
        chair_->stats.pictures++;
    return n;
}

// The core writes straight into the buffer that goes to the graphics chip. Nothing is copied on the way.
QSGNode *HairLayer::ribbons(QSGNode *old, size_t count) {
    auto *place = static_cast<QSGTransformNode *>(old);
    auto *g = place ? static_cast<QSGGeometryNode *>(place->firstChild()) : nullptr;
    if (!g || size_t(g->geometry()->vertexCount()) != count) {
        delete place;
        const int rows = layer_ == 2 ? 4 : 31, strands = int(count) / (rows * 4);
        auto *geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), int(count), strands * (rows - 1) * 18);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        geometry->setVertexDataPattern(QSGGeometry::DynamicPattern);
        quint16 *i = geometry->indexDataAsUShort();
        for (int s = 0; s < strands; s++)
            for (int r = 0; r < rows - 1; r++)
                for (int q = 0; q < 3; q++) {
                    const int a = (s * rows + r) * 4 + q;
                    for (int x : {a, a + 1, a + 4, a + 1, a + 5, a + 4})
                        *i++ = quint16(x);
                }
        auto *material = new QSGVertexColorMaterial;
        material->setFlag(QSGMaterial::Blending);
        g = new QSGGeometryNode;
        g->setGeometry(geometry);
        g->setMaterial(material);
        g->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
        place = new QSGTransformNode;
        place->appendChildNode(g);
    }
    QMatrix4x4 m;
    m.scale(float(1 / pixels_));
    place->setMatrix(m);
    if (chair_->core().mesh(layer_, float(pixels_), static_cast<salon_Vertex *>(g->geometry()->vertexData()), count) != Core::Ok)
        qWarning("no hair in layer %d", layer_);
    g->markDirty(QSGNode::DirtyGeometry);
    return place;
}

// Without a graphics chip Qt cannot draw triangles. Then the same ribbons are painted into a picture, more coarsely.
QSGNode *HairLayer::picture(QSGNode *old, size_t count) {
    std::vector<salon_Vertex> v(count);
    if (chair_->core().mesh(layer_, 1, v.data(), count) != Core::Ok)
        return old;
    const QRect box(-320, -300, 640, 820);
    QImage image(box.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(-box.topLeft());
    p.setPen(Qt::NoPen);
    const size_t rows = layer_ == 2 ? 4 : 31, skip = layer_ == 2 ? 3 : 5;
    for (size_t s = 0; s < count / (rows * 4); s++)
        for (size_t r = 0; r + skip < rows; r += skip) {
            const salon_Vertex *a = &v[(s * rows + r) * 4], *b = a + skip * 4;
            if (!a[1].rgba)
                continue;
            p.setBrush(QColor(a[1].rgba & 0xff, a[1].rgba >> 8 & 0xff, a[1].rgba >> 16 & 0xff));
            const QPointF quad[] = {{a[0].x, a[0].y}, {a[3].x, a[3].y}, {b[3].x, b[3].y}, {b[0].x, b[0].y}};
            p.drawConvexPolygon(quad, 4);
        }
    p.end();
    auto *n = static_cast<QSGSimpleTextureNode *>(old);
    if (!n) {
        n = new QSGSimpleTextureNode;
        n->setOwnsTexture(true);
    }
    n->setTexture(window()->createTextureFromImage(image));
    n->setRect(box);
    return n;
}
