#include "hair.h"
#include <QElapsedTimer>

static_assert(sizeof(salon_Vertex) == 12 * sizeof(float));

Hair::Hair(QQuick3DObject *parent) : QQuick3DGeometry(parent) {
    connect(this, &Hair::changed, this, &Hair::rebuild);
}

void Hair::setChair(Chair *chair) {
    if (chair_ == chair)
        return;
    if (chair_)
        chair_->disconnect(this);
    chair_ = chair;
    if (chair) {
        connect(chair, &Chair::redraw, this, &Hair::rebuild);
        connect(chair, &Chair::characterChanged, this, &Hair::rebuild);
    }
    emit changed();
}

void Hair::rebuild() {
    const size_t count = chair_ && chair_->core().state().strands ? chair_->core().vertices(pieces_) : 0; // nobody yet
    if (count == 0)
        return;
    // While no cut hair lies anywhere, its shape is written once and then left alone.
    bool blank = pieces_;
    if (pieces_)
        for (const salon_Piece &p : chair_->core().state().piece)
            blank = blank && p.state == 0;
    if (blank && blank_ && count == count_)
        return;
    blank_ = false;
    QElapsedTimer t;
    t.start();
    if (count != count_) {
        count_ = count;
        clear();
        setStride(sizeof(salon_Vertex));
        setPrimitiveType(PrimitiveType::Triangles);
        addAttribute(Attribute::PositionSemantic, 0, Attribute::F32Type);
        addAttribute(Attribute::NormalSemantic, 12, Attribute::F32Type); // the direction of the strand
        addAttribute(Attribute::TexCoord0Semantic, 24, Attribute::F32Type); // half the width, how far along
        addAttribute(Attribute::ColorSemantic, 32, Attribute::F32Type);
        addAttribute(Attribute::IndexSemantic, 0, Attribute::U32Type);
        const int rows = pieces_ ? Core::PieceRows : Core::Rows, strands = int(count) / (rows * 2);
        const int step = light_ && !pieces_ ? 2 : 1, quads = (rows - 1 + step - 1) / step;
        QByteArray index(qsizetype(strands) * quads * 6 * sizeof(quint32), Qt::Uninitialized);
        auto *i = reinterpret_cast<quint32 *>(index.data());
        for (int s = 0; s < strands; s++)
            for (int r = 0; r < rows - 1; r += step) {
                const quint32 a = (s * rows + r) * 2, b = (s * rows + std::min(r + step, rows - 1)) * 2;
                for (quint32 x : {a, a + 1, b, a + 1, b + 1, b})
                    *i++ = x;
            }
        setIndexData(index);
        setBounds({-600, -700, -600}, {600, 500, 600});
    }
    QByteArray data(qsizetype(count * sizeof(salon_Vertex)), Qt::Uninitialized);
    if (chair_->core().mesh(pieces_, reinterpret_cast<salon_Vertex *>(data.data()), count) != Core::Ok) {
        qWarning("no hair to draw");
        return;
    }
    setVertexData(data);
    blank_ = blank;
    update();
    chair_->stats.mesh.push_back(t.nsecsElapsed() / 1e6f);
}
