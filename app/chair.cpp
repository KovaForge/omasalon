#include "chair.h"
#include <QQuickWindow>
#include <algorithm>
#include <cmath>
#include <QColor>
#include <QCryptographicHash>
#include <QtMath>

static constexpr double Step = 1.0 / 60;
static constexpr float CutRadius = 9, BrushRadius = 34, PushRadius = 46;
// How much a brush does in one step of 1/60 second, in its middle. Holding it still goes on working.
static constexpr float ColourStep = 0.5f, CurlStep = 0.05f, GrowStep = 0.5f, BrushStep = 0.12f;

Chair::Chair(QQuickItem *parent) : QQuickItem(parent) {
    setAcceptTouchEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    connect(this, &Chair::originChanged, this, &Chair::eyeChanged);
    if (!core_.usable())
        qFatal("the game core does not fit this program");
}

static salon_Body body(const QVariantMap &bodies, const char *name) {
    const QVariantMap b = bodies.value(name).toMap();
    const QVariantList at = b.value("at").toList(), r = b.value("radii").toList();
    return {at.value(0).toFloat(), at.value(1).toFloat(), at.value(2).toFloat(), r.value(0).toFloat(), r.value(1).toFloat(), r.value(2).toFloat()};
}

// The hair and the round bodies it lies on, in the space of docs/CORE_API.md. What the visitor's own file says
// about the bodies counts over what came with the hair.
void Chair::setCharacter(const QVariantMap &c) {
    const QVariantMap hair = c.value("hair").toMap();
    const QVariantMap bodies = c.contains("bodies") ? c.value("bodies").toMap() : hair.value("bodies").toMap();
    std::vector<salon_Lock> locks;
    for (const QVariant &v : hair.value("locks").toList()) {
        const QVariantMap l = v.toMap();
        const QVariantList p = l.value("p").toList();
        if (p.size() != 9) {
            qWarning("the character file has a lock without nine points");
            return;
        }
        salon_Lock out{l.value("strands").toUInt(), l.value("round").toUInt(), l.value("width").toFloat(), l.value("curl").toFloat(), {}};
        for (int k = 0; k < 9; k++) {
            const QVariantList q = p[k].toList();
            out.p[k] = {q.value(0).toFloat(), q.value(1).toFloat(), q.value(2).toFloat()};
        }
        locks.push_back(out);
    }
    const salon_Character who{body(bodies, "head"), body(bodies, "neck"), body(bodies, "shoulders"),
        float(floor_ > 0 ? -floor_ : c.value("floor", hair.value("floor", -430)).toDouble()),
        QColor(c.value("hairColour").toString()).rgb() & 0xffffff, 0};
    release(true); // a finger that is still down belongs to whoever sat here before
    if (core_.setup(who, locks) != Core::Ok) {
        qWarning("the character file has hair that the core does not take");
        return;
    }
    character_ = c;
    // Strands, their kind and their first colour: a lock that is only drawn a little elsewhere keeps its look.
    QByteArray kind = QByteArray::number(who.colour);
    for (const salon_Lock &l : locks)
        kind += ' ' + QByteArray::number(l.strands) + '/' + QByteArray::number(l.round);
    hair_ = QCryptographicHash::hash(kind, QCryptographicHash::Sha256).left(8);
    recall();
    setYaw(0);
    emit characterChanged();
    changed();
}

void Chair::keep(Looks *looks) {
    looks_ = looks;
    if (character_.isEmpty())
        return;
    recall();
    changed();
}

// The file is named after the visitor, and only letters of the name count.
static QString fileOf(const QVariantMap &character) {
    QString out;
    for (const QChar c : character.value("name").toString().toLower())
        if (c.isLetterOrNumber())
            out += c;
    return out;
}

void Chair::recall() {
    const QString who = fileOf(character_);
    if (!looks_ || who.isEmpty())
        return;
    const auto look = std::make_unique<salon_Look>(core_.state().look);
    if (!looks_->load(who, hair_, core_.state().strands, *look))
        return;
    const auto r = core_.restore(*look);
    check(r);
    if (r != Core::Ok)
        qInfo("the kept look of %s is damaged: they arrive as on the first day", qPrintable(who));
    wake();
}

void Chair::store() {
    const QString who = fileOf(character_);
    if (!looks_ || who.isEmpty())
        return;
    if (core_.altered())
        looks_->save(who, hair_, core_.state().strands, core_.kept());
    else
        looks_->forget(who);
}

void Chair::changed() {
    altered_ = core_.altered();
    emit lookChanged();
    wake();
}

QVector3D Chair::eye() const {
    const qreal w = width() > 0 ? width() : 1080, h = height() > 0 ? height() : 810;
    const qreal far = h / 2 / zoom_ / std::tan(qDegreesToRadians(Fov / 2));
    return QVector3D((w / 2 - origin_.x()) / zoom_, (origin_.y() - h / 2) / zoom_, far);
}

void Chair::geometryChange(const QRectF &now, const QRectF &was) {
    QQuickItem::geometryChange(now, was);
    emit eyeChanged();
}

void Chair::setYaw(qreal degrees) {
    degrees = std::remainder(degrees, 360);
    if (yaw_ == degrees)
        return;
    yaw_ = degrees;
    emit yawChanged();
    wake();
}

// The finger in the space of the head: the camera and the finger turned back by as much as the head is turned.
salon_Reach Chair::reach(QPointF from, QPointF to, float radius) const {
    const float c = std::cos(qDegreesToRadians(yaw_)), s = std::sin(qDegreesToRadians(yaw_));
    auto turned = [c, s](float x, float y, float z) { return salon_Vec3{x * c - z * s, y, x * s + z * c}; };
    const QVector3D e = eye();
    return {turned(e.x(), e.y(), e.z()), turned(from.x(), -from.y(), 0), turned(to.x(), -to.y(), 0), radius};
}

// A finger is wide and hides the edge of what it means, so a stroke that starts this near the head or the hair is
// for the tool. Only clearly beside them does a drag turn the head.
bool Chair::beside(QPointF p) const {
    const salon_State &s = core_.state();
    const double reach = Finger / zoom_;
    const double c = std::cos(qDegreesToRadians(yaw_)), n = std::sin(qDegreesToRadians(yaw_));
    const double wide = std::hypot(s.head.rx * c, s.head.rz * n); // half the width of the head as it is turned
    if (std::hypot(p.x() / (wide + reach), p.y() / (s.head.ry + reach)) < 1)
        return false;
    // The hair as it is seen now, strand by strand: long hair has its points far apart.
    const QVector3D e = eye();
    auto seen = [&](const salon_Point &q) {
        const double x = q.x * c + q.z * n, z = -q.x * n + q.z * c, t = e.z() / std::max(e.z() - z, 1.0);
        return QPointF(e.x() + (x - e.x()) * t, -(e.y() + (q.y - e.y()) * t));
    };
    for (unsigned i = 0; i < s.strands; i++) {
        QPointF a = seen(s.point[i * 16]);
        for (int k = 1; k < 16 && k <= std::ceil(s.look.length[i]); k++) {
            const QPointF b = seen(s.point[i * 16 + k]), way = b - a;
            const double t = std::clamp(QPointF::dotProduct(p - a, way) / (QPointF::dotProduct(way, way) + 1e-6), 0.0, 1.0);
            const QPointF off = p - a - way * t;
            if (std::hypot(off.x(), off.y()) < reach)
                return false;
            a = b;
        }
    }
    return true;
}

void Chair::setTool(const QString &t) {
    if (tool_ == t)
        return;
    release(true);
    tool_ = t;
    emit toolChanged();
}

// A stroke that is going on when the visit ends stays, as if the finger had lifted. A finger that stays down
// does nothing afterwards, also not for the next visitor: only a new touch starts a stroke.
void Chair::setSeated(bool seated) {
    if (seated_ == seated)
        return;
    if (!seated)
        release(false);
    seated_ = seated;
    emit seatedChanged();
}

void Chair::undo() {
    release(true);
    const auto r = core_.undo();
    check(r);
    if (r == Core::Ok) {
        store();
        emit undone();
    }
    changed();
}

void Chair::fresh() {
    release(true);
    const auto r = core_.fresh();
    check(r);
    if (r == Core::Ok) {
        store();
        emit undone(); // to the wish and the sounds it is a step taken back
    }
    changed();
}

void Chair::setFloor(qreal y) {
    if (floor_ == y)
        return;
    floor_ = y;
    emit floorChanged();
    if (character_.isEmpty())
        return;
    check(core_.floor(float(-y)));
    wake();
}

bool Chair::hairAt(qreal x, qreal y, qreal z) const {
    const salon_State &s = core_.state();
    for (unsigned i = 0; i < s.strands; i++)
        // A stub that is left at the root holds nothing.
        for (int k = 0; k < 15 && s.look.length[i] >= 2 && k < s.look.length[i]; k++) {
            // The nearest place between two points: on long hair they are far apart.
            const salon_Point &a = s.point[i * 16 + k], &b = s.point[i * 16 + k + 1];
            const QVector3D from(a.x, a.y, a.z), way = QVector3D(b.x, b.y, b.z) - from, to(x, y, z);
            const float left = std::min(1.f, s.look.length[i] - k);
            const float t = std::clamp(QVector3D::dotProduct(to - from, way) / (way.lengthSquared() + 1e-6f), 0.f, left);
            if ((from + way * t - to).length() < 14)
                return true;
        }
    return false;
}

void Chair::check(Core::Result r) {
    if (r == Core::Crashed)
        qWarning("the game core crashed and went back to the last good look: %s", core_.lastCrash().c_str());
}

void Chair::press(QPointF p) {
    if (!seated_ || stroke_ || turning_)
        return;
    if (beside(p)) {
        turning_ = true;
        turnFrom_ = p.x();
        turnAt_ = yaw_;
        return;
    }
    if (core_.begin() != Core::Ok)
        return;
    stroke_ = true;
    at_ = stepped_ = used_ = p;
    emit busyChanged();
    emit atChanged();
    use(true); // a tap does something at once
    wake();
}

void Chair::drag(QPointF p) {
    if (turning_) {
        setYaw(turnAt_ + (p.x() - turnFrom_) * 0.5);
        return;
    }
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
    else if (tool_ == "brush") { t = Core::Brush; amount = BrushStep; }
    const unsigned pieces = core_.state().next_piece;
    const auto r = core_.apply(t, reach(used_, at_, radius), amount, colour_.rgb() & 0xffffff);
    const QPointF way = at_ - used_;
    used_ = at_;
    check(r);
    // The pieces are kept in a ring: CRUMBS in core/salon.blood.
    const int ring = 96;
    const int cut = (int(core_.state().next_piece) - int(pieces) + ring) % ring;
    emit used(tool_, first, r == Core::Ok ? cut : -1, std::hypot(way.x(), way.y()));
    if (r != Core::Ok)
        return;
    wake();
}

void Chair::release(bool cancelled) {
    finger_ = -1;
    turning_ = false;
    if (!stroke_)
        return;
    if (!cancelled && at_ != used_)
        use();
    stroke_ = false;
    const auto r = cancelled ? core_.cancel() : core_.end();
    check(r);
    if (!cancelled && r == Core::Ok)
        store();
    emit stopped(tool_, cancelled);
    emit busyChanged();
    changed();
}

// The finger on the visitor is told from touchEvent. What a tap on a tile can change is heard from here.
void Chair::timeTouches(QQuickWindow *window) {
    log_ = new TouchLog(window);
    connect(this, &Chair::toolChanged, log_, &TouchLog::reacted);
    connect(this, &Chair::lookChanged, log_, &TouchLog::reacted);
    if (window->metaObject()->indexOfSignal("phaseChanged()") >= 0) // Done, and the way back
        connect(window, SIGNAL(phaseChanged()), log_, SLOT(reacted()));
}

// One finger works. Others, and a resting palm, change nothing.
void Chair::touchEvent(QTouchEvent *e) {
    e->accept();
    if (e->type() == QEvent::TouchCancel)
        return release(true);
    if (log_)
        log_->ownFinger(true); // lifting this finger changes the look; that is not another finger's doing
    for (const QEventPoint &p : e->points()) {
        const QPointF at = point(p.position()), was = at_;
        const qreal turned = yaw_;
        const bool working = stroke_;
        bool seen = false; // the picture changes
        if (p.state() == QEventPoint::Pressed && finger_ < 0 && !stroke_ && !turning_) {
            press(at);
            finger_ = p.id();
            seen = stroke_;
        } else if (p.id() == finger_ && p.state() == QEventPoint::Updated) {
            drag(at);
            seen = at_ != was || yaw_ != turned;
        } else if (p.id() == finger_ && p.state() == QEventPoint::Released) {
            drag(at);
            release(false);
            seen = working || yaw_ != turned;
        }
        if (log_ && seen)
            log_->changed(p.id(), p.state());
    }
    if (log_)
        log_->ownFinger(false);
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
    // Starting from rest, one step is due at once: a picture can follow within a few milliseconds, and without a
    // step nothing would move, so the clock would stop again with the step never taken.
    if (!clock_.isValid()) {
        clock_.start();
        late_ = Step;
    }
    window()->update();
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
        check(core_.step(reach(at_ - d, at_, stroke_ ? PushRadius : 0)));
        stepped_ = at_;
        if (stroke_ && tool_ != "cut")
            use();
        stats.steps++;
        stats.step.push_back(t.nsecsElapsed() / 1e6f);
    }
    emit redraw();
    if (core_.moving())
        wake();
    else {
        clock_.invalidate();
        late_ = 0;
        emit rested();
    }
}
