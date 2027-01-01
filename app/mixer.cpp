#include "mixer.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

static uint32_t word(const std::vector<unsigned char> &d, size_t at, int bytes) {
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= uint32_t(d[at + i]) << (8 * i);
    return v;
}

// The samples of a 16 bit mono 48 kHz WAV file, or nothing if it is anything else.
static std::vector<int16_t> wav(const std::filesystem::path &file) {
    std::ifstream f(file, std::ios::binary);
    const std::vector<unsigned char> d{std::istreambuf_iterator<char>(f), {}};
    bool right = false;
    if (d.size() < 12 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4))
        return {};
    for (size_t at = 12; at + 8 <= d.size();) {
        const size_t size = word(d, at + 4, 4);
        if (size > d.size() - at - 8)
            break;
        if (!std::memcmp(d.data() + at, "fmt ", 4) && size >= 16)
            right = word(d, at + 8, 2) == 1 && word(d, at + 10, 2) == 1 && word(d, at + 12, 4) == Mixer::Rate && word(d, at + 22, 2) == 16;
        if (!std::memcmp(d.data() + at, "data", 4) && right) {
            std::vector<int16_t> out(size / 2);
            for (size_t i = 0; i < out.size(); i++) out[i] = int16_t(word(d, at + 8 + 2 * i, 2));
            return out;
        }
        at += 8 + size + (size & 1);
    }
    return {};
}

int Mixer::load(const std::string &folder) {
    std::vector<std::filesystem::path> files;
    std::error_code error;
    for (const auto &e : std::filesystem::directory_iterator(folder, error))
        if (e.path().extension() == ".wav")
            files.push_back(e.path());
    std::sort(files.begin(), files.end());
    int taken = 0;
    for (const auto &file : files) {
        auto samples = wav(file);
        if (samples.empty())
            continue;
        std::string name = file.stem().string();
        const size_t dash = name.rfind('-');
        if (dash != std::string::npos && dash + 1 < name.size() && name.find_first_not_of("0123456789", dash + 1) == std::string::npos)
            name.resize(dash);
        sounds_[name].push_back(std::move(samples));
        taken++;
    }
    return taken;
}

void Mixer::play(const std::string &name, float gain) {
    const std::lock_guard<std::mutex> hold(lock_);
    const auto found = sounds_.find(name);
    if (muted_ || found == sounds_.end())
        return;
    const size_t n = found->second.size();
    dice_ ^= dice_ << 13, dice_ ^= dice_ >> 17, dice_ ^= dice_ << 5;
    size_t v = dice_ % n;
    const auto before = last_.find(name);
    if (before != last_.end() && n > 1 && v == before->second)
        v = (v + 1 + dice_ / n % (n - 1)) % n;
    last_[name] = v;
    if (voices_.size() >= 16) // an eager child: the oldest sound makes room
        voices_.erase(voices_.begin());
    voices_.push_back({&found->second[v], name, v, 0, gain, gain, 1, false, std::chrono::steady_clock::now()});
}

void Mixer::say(std::vector<int16_t> sentence) {
    const std::lock_guard<std::mutex> hold(lock_);
    std::erase_if(voices_, [](const Voice &v) { return v.name == "voice"; });
    sentence_ = std::move(sentence);
    if (muted_ || sentence_.empty())
        return;
    voices_.push_back({&sentence_, "voice", 0, 0, 1, 1, 1, false, std::chrono::steady_clock::now()});
}

void Mixer::loop(const std::string &name, float gain) {
    const std::lock_guard<std::mutex> hold(lock_);
    const auto found = sounds_.find(name);
    if (muted_ || found == sounds_.end())
        return;
    for (Voice &v : voices_)
        if (v.looping && v.name == name) {
            v.gain = gain;
            return;
        }
    voices_.push_back({&found->second[0], name, 0, 0, gain, 0, 1, true, std::chrono::steady_clock::now()});
}

// A stopped loop fades as a sound that is played once, and may be started again meanwhile.
void Mixer::stop(const std::string &name) {
    const std::lock_guard<std::mutex> hold(lock_);
    for (Voice &v : voices_)
        if (v.looping && v.name == name) {
            v.looping = false;
            v.gain = 0;
        }
}

void Mixer::stopAll(bool butVoice) {
    const std::lock_guard<std::mutex> hold(lock_);
    std::erase_if(voices_, [butVoice](const Voice &v) { return !butVoice || v.name != "voice"; });
}

void Mixer::duck(bool on) {
    const std::lock_guard<std::mutex> hold(lock_);
    duckTo_ = on ? 0.2f : 1.0f;
}

void Mixer::setMuted(bool muted) {
    const std::lock_guard<std::mutex> hold(lock_);
    muted_ = muted;
    if (muted)
        voices_.clear();
}

void Mixer::render(int16_t *out, size_t frames) {
    const std::lock_guard<std::mutex> hold(lock_);
    constexpr float Ramp = 1.0f / (0.03f * Rate); // from silent to full in 30 ms
    // A short sound that has waited for a speaker is dropped: late, and with all the others, it is only noise.
    const auto now = std::chrono::steady_clock::now();
    std::erase_if(voices_, [&](const Voice &v) { return !v.looping && now - v.heard > std::chrono::milliseconds(300); });
    for (Voice &v : voices_) v.heard = now;
    for (size_t i = 0; i < frames; i++) {
        float sum = 0;
        ducked_ += std::clamp(duckTo_ - ducked_, -Ramp, Ramp);
        for (Voice &v : voices_) {
            if (v.looping && v.at >= v.samples->size())
                v.at = 0;
            v.now += std::clamp(v.gain - v.now, -Ramp, Ramp);
            if (v.gain == 0 && v.now == 0)
                v.fade = 0;
            if (v.at < v.samples->size())
                // A stopped loop that reaches its end goes round once more while it fades.
                sum += (*v.samples)[v.at++] * v.now * (v.name == "voice" ? 1 : ducked_);
            if (v.gain == 0 && v.at >= v.samples->size())
                v.at = 0;
        }
        out[i] = int16_t(std::clamp(sum, -32767.0f, 32767.0f));
    }
    std::erase_if(voices_, [](const Voice &v) { return v.fade == 0 || (!v.looping && v.gain != 0 && v.at >= v.samples->size()); });
}

bool Mixer::idle() const {
    const std::lock_guard<std::mutex> hold(lock_);
    return voices_.empty();
}

std::vector<Mixer::Playing> Mixer::playing() const {
    const std::lock_guard<std::mutex> hold(lock_);
    std::vector<Playing> out;
    for (const Voice &v : voices_) out.push_back({v.name, v.variation, v.looping, v.gain});
    return out;
}
