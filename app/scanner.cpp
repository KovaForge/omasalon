#include "scanner.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QPainter>
#include <QQuickWindow>
#include <QScreen>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>
#include "qr.h"
#include "talk.h"

// Plain V4L2 with mapped buffers, as the camera app of Omarchy A does it. The iPad's camera gives NV12 through
// the single-planar interface, a webcam YUYV or NV12. Cameras with the multi-planar interface work too. Only the
// brightness is read.
namespace {

int xioctl(int fd, unsigned long request, void *arg) {
    int r;
    do r = ::ioctl(fd, request, arg);
    while (r < 0 && errno == EINTR);
    return r;
}

struct Camera {
    int fd = -1;
    CameraMount mount;
    uint32_t type = 0;
    int width = 0, height = 0, stride = 0, step = 1; // step: bytes from one brightness value to the next
    bool planes = false;
    struct Map { void *at; size_t length; };
    std::vector<Map> maps; // the first plane of each buffer
    ~Camera() {
        if (fd < 0)
            return;
        xioctl(fd, VIDIOC_STREAMOFF, &type);
        for (const Map &m : maps) ::munmap(m.at, m.length);
        ::close(fd);
    }

    bool open(const QByteArray &node, bool frontOnly) {
        fd = ::open(node.constData(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            return false;
        v4l2_capability cap{};
        if (xioctl(fd, VIDIOC_QUERYCAP, &cap) < 0)
            return false;
        const uint32_t can = cap.capabilities & V4L2_CAP_DEVICE_CAPS ? cap.device_caps : cap.capabilities;
        planes = !(can & V4L2_CAP_VIDEO_CAPTURE) && (can & V4L2_CAP_VIDEO_CAPTURE_MPLANE);
        if (!(can & (V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_VIDEO_CAPTURE_MPLANE)) || !(can & V4L2_CAP_STREAMING)
            || (can & (V4L2_CAP_VIDEO_M2M | V4L2_CAP_VIDEO_M2M_MPLANE)))
            return false;
        v4l2_control looks{};
        looks.id = V4L2_CID_CAMERA_ORIENTATION;
        if (xioctl(fd, VIDIOC_G_CTRL, &looks) == 0)
            mount.facing = looks.value == V4L2_CAMERA_ORIENTATION_FRONT  ? CameraMount::Front
                           : looks.value == V4L2_CAMERA_ORIENTATION_BACK ? CameraMount::Back
                                                                         : CameraMount::Unknown;
        if (frontOnly && mount.facing != CameraMount::Front)
            return false;
        v4l2_control turned{};
        turned.id = V4L2_CID_CAMERA_SENSOR_ROTATION;
        if (xioctl(fd, VIDIOC_G_CTRL, &turned) == 0)
            mount.rotation = turned.value;
        type = planes ? V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE : V4L2_BUF_TYPE_VIDEO_CAPTURE;
        for (const uint32_t format : {V4L2_PIX_FMT_NV12, V4L2_PIX_FMT_NV12M, V4L2_PIX_FMT_YUYV}) {
            v4l2_format f{};
            f.type = type;
            if (planes) {
                f.fmt.pix_mp.width = 1280;
                f.fmt.pix_mp.height = 720;
                f.fmt.pix_mp.pixelformat = format;
            } else {
                f.fmt.pix.width = 1280;
                f.fmt.pix.height = 720;
                f.fmt.pix.pixelformat = format;
            }
            if (xioctl(fd, VIDIOC_S_FMT, &f) < 0)
                continue;
            const uint32_t got = planes ? f.fmt.pix_mp.pixelformat : f.fmt.pix.pixelformat;
            if (got != format)
                continue;
            width = int(planes ? f.fmt.pix_mp.width : f.fmt.pix.width);
            height = int(planes ? f.fmt.pix_mp.height : f.fmt.pix.height);
            step = format == V4L2_PIX_FMT_YUYV ? 2 : 1;
            stride = int(planes ? f.fmt.pix_mp.plane_fmt[0].bytesperline : f.fmt.pix.bytesperline);
            if (stride < width * step)
                stride = width * step;
            return width > 0 && height > 0 && start();
        }
        return false;
    }

    bool start() {
        v4l2_requestbuffers want{};
        want.count = 4;
        want.type = type;
        want.memory = V4L2_MEMORY_MMAP;
        if (xioctl(fd, VIDIOC_REQBUFS, &want) < 0 || want.count == 0)
            return false;
        for (uint32_t i = 0; i < want.count; i++) {
            v4l2_buffer b{};
            v4l2_plane p[VIDEO_MAX_PLANES]{};
            b.type = type;
            b.memory = V4L2_MEMORY_MMAP;
            b.index = i;
            if (planes) {
                b.m.planes = p;
                b.length = VIDEO_MAX_PLANES;
            }
            if (xioctl(fd, VIDIOC_QUERYBUF, &b) < 0)
                return false;
            const size_t length = planes ? p[0].length : b.length;
            void *at = ::mmap(nullptr, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off_t(planes ? p[0].m.mem_offset : b.m.offset));
            if (at == MAP_FAILED)
                return false;
            maps.push_back({at, length});
            if (xioctl(fd, VIDIOC_QBUF, &b) < 0)
                return false;
        }
        return xioctl(fd, VIDIOC_STREAMON, &type) == 0;
    }

    // Waits a little for a picture, and gives its brightness. Null: none this time.
    QImage frame() {
        pollfd p{fd, POLLIN, 0};
        if (::poll(&p, 1, 100) <= 0)
            return {};
        v4l2_buffer b{};
        v4l2_plane pl[VIDEO_MAX_PLANES]{};
        b.type = type;
        b.memory = V4L2_MEMORY_MMAP;
        if (planes) {
            b.m.planes = pl;
            b.length = VIDEO_MAX_PLANES;
        }
        if (xioctl(fd, VIDIOC_DQBUF, &b) < 0)
            return {};
        QImage out;
        if (b.index < maps.size() && maps[b.index].length >= size_t(stride) * size_t(height)) {
            out = QImage(width, height, QImage::Format_Grayscale8);
            const auto *from = static_cast<const uint8_t *>(maps[b.index].at);
            for (int y = 0; y < height; y++) {
                uchar *to = out.scanLine(y);
                for (int x = 0; x < width; x++) to[x] = from[size_t(y) * stride + size_t(x) * step];
            }
        }
        xioctl(fd, VIDIOC_QBUF, &b);
        return out;
    }
};

// Whether the panel itself is upright: the first mode of its connected DRM connector. False where nothing says.
bool panelPortrait() {
    // Files under /sys say they are empty until read: they are read whole.
    const auto text = [](const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly | QIODevice::Unbuffered) ? f.readAll() : QByteArray();
    };
    const QString drm = "/sys/class/drm/";
    for (const QString &c : QDir(drm).entryList({"card*-*"}, QDir::Dirs | QDir::System, QDir::Name)) {
        if (text(drm + c + "/status").trimmed() != "connected")
            continue;
        const auto size = text(drm + c + "/modes").split('\n').value(0).split('x');
        if (size.size() == 2)
            return size[1].toInt() > size[0].toInt();
    }
    return false;
}

// The Wayland output transform behind Qt's screen orientation, as in the Camera app of Omarchy A
// (src/core/orientation.cpp, MIT, Copyright (c) 2026 OrchardLinux contributors and John Beatty).
int outputTransform(Qt::ScreenOrientation o, bool portrait) {
    if (portrait) {
        switch (o) {
        case Qt::InvertedLandscapeOrientation: return 90;
        case Qt::InvertedPortraitOrientation: return 180;
        case Qt::LandscapeOrientation: return 270;
        default: return 0;
        }
    }
    switch (o) {
    case Qt::PortraitOrientation: return 90;
    case Qt::InvertedLandscapeOrientation: return 180;
    case Qt::InvertedPortraitOrientation: return 270;
    default: return 0;
    }
}

} // namespace

// The rule of the same app: on the device held upright the picture is (360 - rotation) clockwise; a turn of the screen
// counts against a camera at the front and with one at the back. A camera that does not say where it looks, as one on a
// cable, is not turned with the screen.
void drawCamera(QPainter *painter, const QSizeF &item, const QImage &seen, CameraMount camera, int transform) {
    const int screen = camera.facing == CameraMount::Front ? -transform : camera.facing == CameraMount::Back ? transform : 0;
    const int turn = (((360 - camera.rotation + screen) % 360) + 360) % 360;
    const QSizeF upright = turn % 180 ? QSizeF(seen.height(), seen.width()) : QSizeF(seen.size());
    const QSizeF shown = upright.scaled(item, Qt::KeepAspectRatio);
    const QSizeF drawn = turn % 180 ? shown.transposed() : shown; // before it is turned
    painter->save();
    painter->translate(item.width() / 2, item.height() / 2);
    if (camera.facing != CameraMount::Back)
        painter->scale(-1, 1);
    painter->rotate(turn);
    painter->drawImage(QRectF(QPointF(-drawn.width() / 2, -drawn.height() / 2), drawn), seen);
    painter->restore();
}

Scanner::Scanner(QQuickItem *parent) : QQuickPaintedItem(parent) {}
Scanner::~Scanner() { stop(); }

void Scanner::setScanning(bool scanning) {
    if (scanning_ == scanning)
        return;
    stop();
    scanning_ = scanning;
    trouble_.clear();
    emit troubleChanged();
    emit scanningChanged();
    update();
    if (!scanning)
        return;
    stop_ = false;
    thread_.reset(QThread::create([this] {
        const QStringList nodes = QDir("/dev").entryList({"video*"}, QDir::System, QDir::Name);
        std::unique_ptr<Camera> camera;
        for (const bool frontOnly : {true, false}) // the camera that looks at the grown-up, if the device says which
            for (const QString &name : nodes) {
                if (camera || stop_)
                    break;
                auto c = std::make_unique<Camera>();
                if (c->open("/dev/" + name.toLatin1(), frontOnly))
                    camera = std::move(c);
            }
        if (!camera) {
            QMetaObject::invokeMethod(this, [this] {
                trouble_ = "No camera could be opened. Close other camera apps and try again.";
                emit troubleChanged();
            });
            return;
        }
        QElapsedTimer looked;
        looked.start();
        const CameraMount mount = camera->mount;
        const bool portrait = panelPortrait();
        while (!stop_) {
            const QImage image = camera->frame();
            if (image.isNull() || looked.elapsed() < 100)
                continue;
            looked.restart();
            const QString text = readQr(image.constBits(), image.width(), image.height(), int(image.bytesPerLine()));
            QMetaObject::invokeMethod(this, [this, image, text, mount, portrait] {
                if (!scanning_)
                    return;
                seen_ = image;
                camera_ = mount;
                // Asked with every picture, so that a turn of the iPad is followed while it scans.
                if (window() && window()->screen())
                    transform_ = outputTransform(window()->screen()->orientation(), portrait);
                update();
                if (talk::Key::plausible(text)) {
                    setScanning(false);
                    emit found(text);
                }
            });
        }
    }));
    thread_->start(QThread::LowPriority);
}

void Scanner::stop() {
    stop_ = true;
    if (thread_)
        thread_->wait();
    thread_.reset();
    seen_ = {};
}

void Scanner::paint(QPainter *painter) {
    painter->fillRect(boundingRect(), Qt::black);
    if (seen_.isNull())
        return;
    drawCamera(painter, boundingRect().size(), seen_, camera_, transform_);
}
