#include "sounds.h"
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <algorithm>

// PipeWire asks for sound on its own thread.
static void process(void *data);
static void changed(void *data, pw_stream_state, pw_stream_state state, const char *);
static const pw_stream_events events = [] {
    pw_stream_events e{};
    e.version = PW_VERSION_STREAM_EVENTS;
    e.process = process;
    e.state_changed = changed;
    return e;
}();

namespace { struct Output { Sounds *sounds; pw_stream *stream; }; }
static Output output;

// A restarted PipeWire leaves the stream in error, or unconnected. It does not come back by itself.
static void changed(void *data, pw_stream_state, pw_stream_state state, const char *) {
    if (state == PW_STREAM_STATE_ERROR || state == PW_STREAM_STATE_UNCONNECTED)
        static_cast<Output *>(data)->sounds->lost();
}

static void process(void *data) {
    auto *o = static_cast<Output *>(data);
    pw_buffer *b = pw_stream_dequeue_buffer(o->stream);
    if (!b)
        return;
    spa_data &d = b->buffer->datas[0];
    if (d.data) {
        uint32_t frames = d.maxsize / sizeof(int16_t);
        if (b->requested)
            frames = std::min<uint32_t>(frames, b->requested);
        o->sounds->render(static_cast<int16_t *>(d.data), frames);
        d.chunk->offset = 0;
        d.chunk->stride = sizeof(int16_t);
        d.chunk->size = frames * sizeof(int16_t);
    }
    pw_stream_queue_buffer(o->stream, b);
}

Sounds::Sounds(const QString &folder, QObject *parent) : QObject(parent) {
    if (mixer_.load(folder.toStdString()) == 0)
        qWarning("no sounds in %s", qPrintable(folder));
    connect(&rest_, &QTimer::timeout, this, [this] {
        quiet_ = mixer_.idle() ? quiet_ + 1 : 0;
        if (quiet_ >= 5 && running_ && stream_ && !lost_) {
            pw_thread_loop_lock(loop_);
            pw_stream_set_active(stream_, false);
            pw_thread_loop_unlock(loop_);
            running_ = false;
            rest_.stop();
        }
    });
}

bool Sounds::open() {
    pw_init(nullptr, nullptr);
    loop_ = pw_thread_loop_new("omasalon-sound", nullptr);
    if (!loop_)
        return false;
    if (!connectStream() || pw_thread_loop_start(loop_) < 0) {
        if (stream_)
            pw_stream_destroy(stream_);
        stream_ = nullptr;
        pw_thread_loop_destroy(loop_);
        loop_ = nullptr;
        pw_deinit();
        return false;
    }
    running_ = true;
    rest_.start(1000);
    return true;
}

bool Sounds::connectStream() {
    // 256 frames are 5 ms: most of the 50 ms from touch to sound are the screen's and the speaker's.
    pw_properties *about = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback",
        PW_KEY_MEDIA_ROLE, "Game", PW_KEY_APP_NAME, "OmaSalon", PW_KEY_NODE_LATENCY, "256/48000", nullptr);
    output = {this, nullptr};
    stream_ = pw_stream_new_simple(pw_thread_loop_get_loop(loop_), "OmaSalon", about, &events, &output);
    if (!stream_)
        return false;
    output.stream = stream_;
    uint8_t space[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(space, sizeof space);
    spa_audio_info_raw info{};
    info.format = SPA_AUDIO_FORMAT_S16_LE;
    info.rate = Mixer::Rate;
    info.channels = 1;
    info.position[0] = SPA_AUDIO_CHANNEL_MONO;
    const spa_pod *format = spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &info);
    const auto flags = pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS);
    return pw_stream_connect(stream_, PW_DIRECTION_OUTPUT, PW_ID_ANY, flags, &format, 1) >= 0;
}

Sounds::~Sounds() {
    if (loop_)
        pw_thread_loop_stop(loop_);
    if (stream_)
        pw_stream_destroy(stream_);
    if (loop_) {
        pw_thread_loop_destroy(loop_);
        pw_deinit();
    }
}

void Sounds::wake() {
    quiet_ = 0;
    if (!loop_)
        return;
    // The next touch after PipeWire went away opens a new stream, and tries again at most once a second.
    if (lost_ && (!tried_.isValid() || tried_.elapsed() >= 1000)) {
        tried_.start();
        pw_thread_loop_lock(loop_);
        if (stream_)
            pw_stream_destroy(stream_);
        stream_ = nullptr;
        lost_ = false;
        if (!connectStream()) {
            if (stream_)
                pw_stream_destroy(stream_);
            stream_ = nullptr;
            lost_ = true;
        }
        pw_thread_loop_unlock(loop_);
        running_ = stream_ != nullptr;
        if (running_)
            rest_.start(1000);
        return;
    }
    if (!stream_ || running_)
        return;
    pw_thread_loop_lock(loop_);
    pw_stream_set_active(stream_, true);
    pw_thread_loop_unlock(loop_);
    running_ = true;
    rest_.start(1000);
}

void Sounds::setMuted(bool muted) {
    if (muted_ == muted)
        return;
    muted_ = muted;
    mixer_.setMuted(muted);
    emit mutedChanged();
}

void Sounds::follow(Chair *chair) {
    connect(chair, &Chair::used, this, &Sounds::used);
    connect(chair, &Chair::stopped, this, &Sounds::stopped);
    connect(chair, &Chair::undone, this, [this] {
        wake();
        mixer_.play("undo");
    });
}

void Sounds::bell() {
    wake();
    mixer_.play("bell", 0.8f);
}

void Sounds::step() {
    wake();
    mixer_.play("step", 0.7f);
}

// `first` is the touch itself, `strands` how many strands a cut took (-1: the tool changed no hair).
void Sounds::used(const QString &tool, bool first, int strands, qreal moved) {
    const bool changed = strands >= 0;
    auto due = [&](int ms) { return first || !since_.isValid() || since_.elapsed() >= ms; };
    auto once = [&](const char *name, float gain) {
        wake();
        mixer_.play(name, gain);
        since_.start();
    };
    if (tool == "cut") {
        if (strands > 0 && due(110))
            once("snip", std::min(0.55f + strands / 60.0f, 1.0f)); // fuller in thick hair
        else if (first)
            once("snip", 0.4f); // in the air, or through one thin end
    } else if (tool == "brush") {
        // One swish for each stretch of the way: a fast hand is heard more often and louder, a resting one not at all.
        swept_ = first ? 0 : swept_ + moved;
        if (first)
            once("brush", 0.5f);
        else if (swept_ >= 45 && due(160)) {
            once("brush", std::clamp(float(swept_) / std::max<float>(since_.elapsed(), 1) * 1.6f, 0.35f, 1.0f));
            swept_ = 0;
        }
    } else if (tool == "colour") {
        if (first || (changed && due(220)))
            once("dab", first ? 1.0f : 0.7f);
    } else if (tool == "curl") {
        if (first)
            once("curler-clip", 1);
    } else if (tool == "straighten") {
        if (first)
            once("straightener-click", 1);
        wake();
        mixer_.loop("straightener-glide", std::clamp(float(moved) / 8, 0.25f, 1.0f));
    } else if (tool == "grow") {
        if (first) {
            once("potion-cork", 1);
            changed_.invalidate();
        }
        if (changed) {
            wake();
            mixer_.loop("potion-shimmer");
            changed_.start();
        } else if (changed_.isValid() && changed_.elapsed() > 150) {
            mixer_.stop("potion-shimmer"); // grown as far as it goes
        }
    }
}

void Sounds::stopped(const QString &tool, bool cancelled) {
    mixer_.stop("straightener-glide");
    mixer_.stop("potion-shimmer");
    if (tool == "curl" && !cancelled) {
        wake();
        mixer_.play("curler-spring");
    }
}
