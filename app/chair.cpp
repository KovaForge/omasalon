#include "chair.h"
#include <QImageReader>
#include <QQuickWindow>
#include <algorithm>
#include <cmath>
#include <QColor>

static constexpr double Step = 1.0 / 60;
static constexpr float CutRadius = 9, BrushRadius = 34, PushRadius = 46;
// How much a brush does in one step of 1/60 second, in its middle. Holding it still goes on working.
static constexpr float ColourStep = 0.5f, CurlStep = 0.05f, GrowStep = 0.5f;

Chair::Chair(QQuickItem *parent) : QQuickItem(parent) {
    setAcceptTouchEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    if (!core_.usable())
        qFatal("the game core does not fit this program");
}

// A visitor's hair is drawn as locks, in the units of the drawings: half a stage point, and smaller for a child.
static Core::Result drawnHair(Core &core, const QVariantMap &c) {
    const QVariantMap h = c.value("hair").toMap();
    const QVariantList head = h.value("head").toList();
    const float unit = 0.5f * c.value("scale", 1).toFloat();
    if (head.size() != 4)
        return Core::BadArgument;
    std::vector<salon_Lock> locks;
    for (const QVariant &v : h.value("locks").toList()) {
        const QVariantMap l = v.toMap();
        const QVariantList p = l.value("p").toList();
        if (p.size() != 9)
            return Core::BadArgument;
        salon_Lock out{l.value("front").toUInt(), l.value("strands").toUInt(), l.value("width").toFloat() * unit,
                       l.value("round").toUInt(), l.value("curl").toFloat(), {}};
        for (int k = 0; k < 9; k++)
            out.p[k] = {p[k].toList().value(0).toFloat() * unit, p[k].toList().value(1).toFloat() * unit};
        locks.push_back(out);
    }
    // The core wants the shape of a procedural hairstyle to be sane even when the locks replace it.
    const salon_Character who{head[0].toFloat() * unit, head[1].toFloat() * unit, head[2].toFloat() * unit, head[3].toFloat() * unit,
        200, 80, h.value("width").toFloat() * unit, 372, 0, QColor(c.value("hairColour").toString()).rgb() & 0xffffff,
        0, 0, 0, 0.5f, 1, 1, 0.5f, 0.5f, 0.5f};
    return core.setup(who, locks);
}

void Chair::setCharacter(const QVariantMap &c) {
    const QVariantMap h = c.value("hair").toMap();
    const QVariantList head = h.value("head").toList();
    auto f = [&](const char *k) { return h.value(k).toFloat(); };
    const bool drawn = h.contains("locks");
    if (head.size() != 4) {
        qWarning("the character file has no head");
        return;
    }
    const salon_Character who{head[0].toFloat(), head[1].toFloat(), head[2].toFloat(), head[3].toFloat(),
        f("length"), f("fringe"), f("width"), f("floor"), f("curl"), QColor(h.value("colour").toString()).rgb() & 0xffffff,
        h.value("back").toUInt(), h.value("front").toUInt(), h.value("seed").toUInt(),
        f("parting"), f("sideOut"), f("backOut"), f("sideBend"), f("backBend"), f("fringeBend")};
    if ((drawn ? drawnHair(core_, c) : core_.setup(who)) != Core::Ok) {
        qWarning("the character file has hair that the core does not take");
        return;
    }
    if (floor_ > 0)
        check(core_.floor(float(floor_)));
    character_ = c;
    emit characterChanged();
    emit lookChanged();
    emit crownChanged();
    wake();
}

void Chair::setTool(const QString &t) {
    if (tool_ == t)
        return;
    release(true);
    tool_ = t;
    emit toolChanged();
}

void Chair::undo() {
    release(true);
    const auto r = core_.undo();
    check(r);
    if (r == Core::Ok)
        emit undone();
    emit lookChanged();
    emit crownChanged();
    wake();
}

void Chair::setFloor(qreal y) {
    if (floor_ == y)
        return;
    floor_ = y;
    emit floorChanged();
    if (character_.isEmpty())
        return;
    check(core_.floor(float(y)));
    wake();
}

// Nine colours across the head, each the average of the roots there. The cap under the strands is painted with them,
// so that a colour reaches the scalp.
// Every part of a visitor is drawn in one frame, most of it empty. Keeping only what has something on it
// saves hundreds of megabytes of pictures.
QRectF Chair::inkBox(const QUrl &drawing) {
    QImageReader reader(drawing.toLocalFile());
    const QSize size = reader.size() / 4;
    reader.setScaledSize(size);
    const QImage image = reader.read().convertToFormat(QImage::Format_ARGB32);
    QRect ink;
    for (int y = 0; y < image.height(); y++)
        for (int x = 0; x < image.width(); x++)
            if (qAlpha(image.pixel(x, y)))
                ink |= QRect(x, y, 1, 1);
    if (ink.isEmpty())
        return QRectF(0, 0, 1, 1);
    ink = ink.adjusted(-2, -2, 2, 2) & image.rect();
    return QRectF(qreal(ink.x()) / size.width(), qreal(ink.y()) / size.height(),
                  qreal(ink.width()) / size.width(), qreal(ink.height()) / size.height());
}

bool Chair::hairAt(qreal x, qreal y, bool behind) const {
    const salon_State &s = core_.state();
    for (unsigned i = behind ? 0 : s.back; i < (behind ? s.back : s.strands); i++)
        // A stub that is left at the root holds nothing.
        for (int k = 0; k < 15 && s.look.length[i] >= 2 && k < s.look.length[i]; k++) {
            // The nearest place between two points: on long hair they are far apart.
            const salon_Point &a = s.point[i * 16 + k], &b = s.point[i * 16 + k + 1];
            const double dx = b.x - a.x, dy = b.y - a.y, left = std::min(1.0, double(s.look.length[i]) - k);
            const double t = std::clamp(((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy + 1e-6), 0.0, left);
            if (std::hypot(a.x + dx * t - x, a.y + dy * t - y) < 14)
                return true;
        }
    return false;
}

QVariantList Chair::crown() const {
    static constexpr int Bins = 9;
    const salon_State &s = core_.state();
    const float half = character_.value("hair").toMap().value("head").toList().value(2).toFloat();
    double sum[Bins][4] = {};
    for (unsigned i = s.back; i < s.strands && half > 0; i++) {
        const unsigned colour = s.look.style[i * 16].colour;
        const int bin = std::clamp(int((s.point[i * 16].x / half + 1) * 0.5f * Bins), 0, Bins - 1);
        sum[bin][0] += colour >> 16 & 0xff;
        sum[bin][1] += colour >> 8 & 0xff;
        sum[bin][2] += colour & 0xff;
        sum[bin][3] += 1;
    }
    QVariantList out;
    QColor last(0, 0, 0, 0);
    for (auto &b : sum) {
        if (b[3] > 0) // a little darker than the strands: it is the hair underneath
            last = QColor(int(b[0] / b[3] * 0.8), int(b[1] / b[3] * 0.8), int(b[2] / b[3] * 0.8));
        out.append(last);
    }
    return out;
}

void Chair::check(Core::Result r) {
    if (r == Core::Crashed)
        qWarning("the game core crashed and went back to the last good look: %s", core_.lastCrash().c_str());
}

void Chair::press(QPointF p) {
    if (stroke_ || core_.begin() != Core::Ok)
        return;
    stroke_ = true;
    at_ = stepped_ = used_ = p;
    emit busyChanged();
    emit atChanged();
    use(true); // a tap does something at once
    wake();
}

void Chair::drag(QPointF p) {
    if (!stroke_)
        return;
    at_ = p;
    if (tool_ == "cut") // the scissors follow every move; the brushes work once for each step
        use();
    emit atChanged();
    wake();
}

void Chair::use(bool first) {
    Core::Tool t = Core::Cut;
    float radius = BrushRadius, amount = 1;
    if (tool_ == "cut") radius = CutRadius;
    else if (tool_ == "colour") { t = Core::Colour; amount = ColourStep; }
    else if (tool_ == "curl") { t = Core::Curl; amount = CurlStep; }
    else if (tool_ == "straighten") { t = Core::Curl; amount = -CurlStep; }
    else if (tool_ == "grow") { t = Core::Grow; amount = GrowStep; }
    const unsigned pieces = core_.state().next_piece;
    const auto r = core_.apply(t, used_.x(), used_.y(), at_.x(), at_.y(), radius, amount, colour_.rgb() & 0xffffff);
    const QPointF way = at_ - used_;
    used_ = at_;
    check(r);
    const int ring = int(sizeof core_.state().piece / sizeof core_.state().piece[0]);
    const int cut = (int(core_.state().next_piece) - int(pieces) + ring) % ring;
    emit used(tool_, first, r == Core::Ok ? cut : -1, std::hypot(way.x(), way.y()));
    if (r != Core::Ok)
        return;
    if (t == Core::Colour)
        emit crownChanged();
    wake();
}

void Chair::release(bool cancelled) {
    finger_ = -1;
    if (!stroke_)
        return;
    if (!cancelled && at_ != used_)
        use();
    stroke_ = false;
    check(cancelled ? core_.cancel() : core_.end());
    emit stopped(tool_, cancelled);
    emit busyChanged();
    emit lookChanged();
    emit crownChanged();
    wake();
}

// One finger works. Others, and a resting palm, change nothing.
void Chair::touchEvent(QTouchEvent *e) {
    e->accept();
    if (e->type() == QEvent::TouchCancel)
        return release(true);
    for (const QEventPoint &p : e->points()) {
        const QPointF at = point(p.position());
        if (p.state() == QEventPoint::Pressed && finger_ < 0 && !stroke_) {
            press(at);
            finger_ = p.id();
        } else if (p.id() == finger_ && p.state() == QEventPoint::Updated) {
            drag(at);
        } else if (p.id() == finger_ && p.state() == QEventPoint::Released) {
            drag(at);
            release(false);
        }
    }
}
// Qt also reports this after an ordinary release, when the stroke is already over.
void Chair::touchUngrabEvent() { release(true); }
void Chair::mousePressEvent(QMouseEvent *e) { press(point(e->position())); }
void Chair::mouseMoveEvent(QMouseEvent *e) { drag(point(e->position())); }
void Chair::mouseReleaseEvent(QMouseEvent *e) { drag(point(e->position())); release(false); }
void Chair::mouseUngrabEvent() { if (finger_ < 0) release(true); }

void Chair::itemChange(ItemChange change, const ItemChangeData &data) {
    if (change == ItemSceneChange) {
        disconnect(frames_);
        if (data.window)
            frames_ = connect(data.window, &QQuickWindow::afterAnimating, this, &Chair::tick);
        wake();
    }
    QQuickItem::itemChange(change, data);
}

// Asks for one picture. tick() asks for the next one as long as something moves, and then stops.
void Chair::wake() {
    if (!window())
        return;
    if (!clock_.isValid())
        clock_.start();
    for (QQuickItem *l : std::as_const(layers_))
        l->update();
    window()->update(); // also with no hair layer to ask for it
}

// Runs before each picture, in the window's thread. Hidden windows get no pictures, so nothing runs for them.
void Chair::tick() {
    stats.pictures++; // every picture, a blink too
    if (!clock_.isValid())
        return;
    const double passed = clock_.nsecsElapsed() / 1e9;
    clock_.start();
    stats.gap.push_back(float(passed * 1e3));
    // A screen at about 60 Hz gets exactly one step for each picture: no stutter from rounding.
    late_ = passed > 0.012 && passed < 0.021 ? Step : std::min(late_ + passed, 3 * Step);
    for (; late_ >= Step * 0.999; late_ -= Step) {
        QElapsedTimer t;
        t.start();
        const QPointF d = stroke_ ? at_ - stepped_ : QPointF();
        check(core_.step(at_.x(), at_.y(), stroke_ ? PushRadius : 0, d.x(), d.y()));
        stepped_ = at_;
        if (stroke_ && tool_ != "cut")
            use();
        stats.steps++;
        stats.step.push_back(t.nsecsElapsed() / 1e6f);
    }
    if (core_.moving())
        wake();
    else {
        clock_.invalidate();
        late_ = 0;
    }
}
