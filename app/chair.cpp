#include "chair.h"
#include <QQuickWindow>
#include <algorithm>

static constexpr double Step = 1.0 / 60;
static constexpr float CutRadius = 9, BrushRadius = 34, PushRadius = 46;

Chair::Chair(QQuickItem *parent) : QQuickItem(parent) {
    setAcceptTouchEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    if (!core_.usable())
        qFatal("the game core does not fit this program");
}

void Chair::setCharacter(const QVariantMap &c) {
    const QVariantMap h = c.value("hair").toMap();
    const QVariantList head = h.value("head").toList();
    auto f = [&](const char *k) { return h.value(k).toFloat(); };
    if (head.size() != 4) {
        qWarning("the character file has no head");
        return;
    }
    const salon_Character who{head[0].toFloat(), head[1].toFloat(), head[2].toFloat(), head[3].toFloat(),
        f("length"), f("fringe"), f("width"), f("floor"), f("curl"), QColor(h.value("colour").toString()).rgb() & 0xffffff,
        h.value("back").toUInt(), h.value("front").toUInt(), h.value("seed").toUInt()};
    if (core_.setup(who) != Core::Ok) {
        qWarning("the character file has hair that the core does not take");
        return;
    }
    character_ = c;
    emit characterChanged();
    emit lookChanged();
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
    check(core_.undo());
    emit lookChanged();
    wake();
}

void Chair::check(Core::Result r) {
    if (r == Core::Crashed)
        qWarning("the game core crashed and went back to the last good look: %s", core_.lastCrash().c_str());
}

void Chair::press(QPointF p) {
    if (stroke_ || core_.begin() != Core::Ok)
        return;
    stroke_ = true;
    at_ = stepped_ = p;
    emit busyChanged();
    drag(p);
}

void Chair::drag(QPointF p) {
    if (!stroke_)
        return;
    const QPointF was = at_;
    at_ = p;
    Core::Tool t = Core::Cut;
    float radius = BrushRadius, amount = 1;
    if (tool_ == "cut") radius = CutRadius;
    else if (tool_ == "colour") t = Core::Colour;
    else if (tool_ == "curl") t = Core::Curl;
    else if (tool_ == "straighten") { t = Core::Curl; amount = -1; }
    else if (tool_ == "grow") t = Core::Grow;
    const auto r = core_.apply(t, was.x(), was.y(), p.x(), p.y(), radius, amount, colour_.rgb() & 0xffffff);
    check(r);
    if (r == Core::Ok)
        emit applied(tool_);
    emit atChanged();
    wake();
}

void Chair::release(bool cancelled) {
    finger_ = -1;
    if (!stroke_)
        return;
    stroke_ = false;
    check(cancelled ? core_.cancel() : core_.end());
    emit busyChanged();
    emit lookChanged();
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
}

// Runs before each picture, in the window's thread. Hidden windows get no pictures, so nothing runs for them.
void Chair::tick() {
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
