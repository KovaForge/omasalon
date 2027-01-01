#include "shape.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlFile>
#include <QVector3D>
#include <algorithm>
#include <cstring>

static constexpr qsizetype Header = 40, Vertex = 40, Other = 24, Name = 16;

void Shape::setSource(const QUrl &source) {
    if (source_ == source)
        return;
    source_ = source;
    load();
}

void Shape::setPlank(bool plank) {
    if (plank_ == plank)
        return;
    plank_ = plank;
    load();
}

void Shape::setTile(const QVector3D &tile) {
    if (tile_ == tile)
        return;
    tile_ = tile;
    load();
}

void Shape::setLying(bool lying) {
    if (lying_ == lying)
        return;
    lying_ = lying;
    load();
}

// The corners with a place in a picture added to each.
static QByteArray mapped(const QByteArray &corners, QVector3D tile, bool lying) {
    const qsizetype n = corners.size() / Vertex;
    QByteArray out(n * (Vertex + 2 * sizeof(float)), Qt::Uninitialized);
    for (qsizetype i = 0; i < n; i++) {
        const char *from = corners.constData() + i * Vertex;
        char *to = out.data() + i * (Vertex + 2 * sizeof(float));
        float at[3];
        std::memcpy(at, from, sizeof at);
        const float place[2] = {at[0] / tile.x() + tile.z(), at[lying ? 2 : 1] / tile.y()};
        std::memcpy(to, from, Vertex);
        std::memcpy(to + Vertex, place, sizeof place);
    }
    return out;
}

void Shape::load() {
    clear();
    targets_.clear();
    QFile f(QQmlFile::urlToLocalFileOrQrc(source_));
    const QByteArray all = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    quint32 vertices = 0, indices = 0, targets = 0;
    float box[6] = {};
    if (all.size() >= Header && all.startsWith("OSM1")) {
        std::memcpy(&vertices, all.constData() + 4, 4);
        std::memcpy(&indices, all.constData() + 8, 4);
        std::memcpy(&targets, all.constData() + 12, 4);
        std::memcpy(box, all.constData() + 16, sizeof box);
    }
    const qsizetype body = Header + vertices * Vertex + indices * qsizetype(4);
    bool whole = vertices && indices % 3 == 0 && targets <= 8 && all.size() == body + targets * (Name + vertices * Other);
    for (qsizetype at = Header + vertices * Vertex; whole && at < body; at += 4) { // no corner that is not there
        quint32 n;
        std::memcpy(&n, all.constData() + at, 4);
        whole = n < vertices;
    }
    if (!whole) {
        if (!source_.isEmpty())
            qWarning("not a mesh: %s", qPrintable(source_.toString()));
    } else {
        setStride(Vertex);
        setPrimitiveType(PrimitiveType::Triangles);
        addAttribute(Attribute::PositionSemantic, 0, Attribute::F32Type);
        addAttribute(Attribute::NormalSemantic, 12, Attribute::F32Type);
        addAttribute(Attribute::ColorSemantic, 24, Attribute::F32Type);
        addAttribute(Attribute::IndexSemantic, 0, Attribute::U32Type);
        if (tile_.x() > 0 && tile_.y() > 0) {
            setStride(Vertex + 2 * sizeof(float));
            addAttribute(Attribute::TexCoord0Semantic, Vertex, Attribute::F32Type);
            setVertexData(mapped(all.mid(Header, vertices * Vertex), tile_, lying_));
        } else {
            setVertexData(all.mid(Header, vertices * Vertex));
        }
        QByteArray triangles = all.mid(Header + vertices * Vertex, indices * qsizetype(4));
        if (plank_) {
            QByteArray kept;
            const char *point = all.constData() + Header;
            for (qsizetype i = 0; i + 12 <= triangles.size(); i += 12) {
                quint32 at[3];
                std::memcpy(at, triangles.constData() + i, sizeof at);
                if (std::all_of(at, at + 3, [&](quint32 n) {
                        return n < vertices && !std::memcmp(point + n * Vertex + 24, point + 24, 16);
                    }))
                    kept.append(triangles.constData() + i, sizeof at);
            }
            triangles = kept;
        }
        setIndexData(triangles);
        setBounds({box[0], box[1], box[2]}, {box[3], box[4], box[5]});
        QByteArray forms;
        for (quint32 t = 0; t < targets; t++) {
            const char *at = all.constData() + body + t * (Name + vertices * Other);
            targets_ << QString::fromLatin1(at, qstrnlen(at, Name));
            // Positions only: with the normals as well, Qt 6.12.1 shows the wrong form from the second one on.
            // The face is lit as the calm one is. Checked by the test "faces".
            addTargetAttribute(t, Attribute::PositionSemantic, forms.size(), Other);
            forms.append(at + Name, vertices * Other);
        }
        if (targets)
            setTargetData(forms);
    }
    update();
    emit changed();
}

QVariantList Models::parts(const QUrl &folder) {
    QFile f(QQmlFile::urlToLocalFileOrQrc(folder) + "/model.json");
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning("no models in %s", qPrintable(folder.toString()));
        return {};
    }
    QVariantList out;
    const QVariantList parts = QJsonDocument::fromJson(f.readAll()).object().toVariantMap().value("parts").toList();
    for (const QVariant &v : parts) {
        QVariantMap part = v.toMap();
        part["file"] = QUrl(folder.toString() + "/" + part.value("mesh").toString());
        out << part;
    }
    return out;
}
