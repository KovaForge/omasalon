// The rendered sounds, measured: variations, level, no clipping, loops without a seam. And how they are played.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
#include "mixer.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failed++; } } while (0)

static double db(double a) { return 20 * std::log10(a / 32768 + 1e-12); }

// The strongest 100 ms with the deep end taken off (one pole at 150 Hz), in dB. A loop is read round its end.
static double loudness(const std::vector<int16_t> &x, bool loop) {
    const size_t window = Mixer::Rate / 10;
    const double k = std::exp(-2 * M_PI * 150 / Mixer::Rate);
    std::vector<double> y;
    double before = 0, out = 0, sum = 0, most = 0;
    for (size_t i = 0; i < x.size() + (loop ? window : 0); i++) {
        const double in = x[i % x.size()];
        out = k * (out + in - before);
        before = in;
        y.push_back(out);
        sum += out * out;
        if (i >= window) sum -= y[i - window] * y[i - window];
        most = std::max(most, sum);
    }
    return db(std::sqrt(most / window));
}

int main(int argc, char **argv) {
    Mixer m;
    CHECK(argc == 2 && m.load(argv[1]) == 50);
    const std::vector<std::string> once{"snip", "brush", "drips", "curler-clip", "curler-spring", "straightener-click", "dab", "potion-cork", "undo", "bell", "step"};
    const std::vector<std::string> loops{"dryer-loop", "water-loop", "straightener-glide", "potion-shimmer"};
    const std::vector<std::string> ends{"dryer-start", "dryer-stop"};
    CHECK(m.sounds().size() == once.size() + loops.size() + ends.size());
    for (const auto &name : once) CHECK(m.sounds().count(name) && m.sounds().at(name).size() >= 4);

    std::printf("%-22s %6s %7s %7s %s\n", "sound", "ms", "peak", "loud", "seam (step at the join / largest step inside)");
    for (const auto &[name, variations] : m.sounds()) {
        const bool loop = std::count(loops.begin(), loops.end(), name);
        const bool gentle = loop || name == "drips" || name.starts_with("dryer");
        for (size_t v = 0; v < variations.size(); v++) {
            const auto &x = variations[v];
            int peak = 0, inside = 0;
            for (size_t i = 0; i < x.size(); i++) {
                peak = std::max(peak, std::abs(int(x[i])));
                if (i) inside = std::max(inside, std::abs(x[i] - x[i - 1]));
            }
            const double loud = loudness(x, loop);
            std::printf("%-19s %2zu %6zu %7.1f %7.1f", name.c_str(), v + 1, x.size() / 48, db(peak), loud);
            CHECK(db(peak) <= -2.8); // nothing clips
            CHECK(std::abs(loud - (gentle ? -24 : -20)) < 1.5); // one level, and a gentler one for what goes on and on
            if (loop) {
                const int seam = std::abs(x.front() - x.back());
                std::printf("  %d / %d", seam, inside);
                CHECK(seam <= inside);
            } else {
                if (name != "dryer-stop") CHECK(std::abs(int(x.front())) < 100); // no click when it starts
                if (name != "dryer-start") CHECK(std::abs(int(x.back())) < 100); // nor when it ends
            }
            std::printf("\n");
            for (size_t w = 0; w < v; w++) CHECK(variations[w] != x);
        }
    }

    // Never the same variation twice in a row.
    size_t last = 99;
    for (int i = 0; i < 200; i++) {
        m.stopAll();
        m.play("snip");
        const size_t now = m.playing().at(0).variation;
        CHECK(now != last);
        last = now;
    }
    // A loop goes round without a gap: what is played is the file, again and again.
    m.stopAll();
    const auto &hum = m.sounds().at("dryer-loop")[0];
    m.loop("dryer-loop");
    std::vector<int16_t> out(hum.size() * 3);
    m.render(out.data(), out.size());
    size_t different = 0;
    for (size_t i = Mixer::Rate / 10; i < out.size(); i++) different += std::abs(out[i] - hum[i % hum.size()]) > 1;
    CHECK(different == 0);
    m.stop("dryer-loop"); // and stops within a moment
    m.render(out.data(), Mixer::Rate / 10);
    CHECK(m.idle());
    // A sound that is played once ends by itself.
    m.play("snip");
    m.render(out.data(), Mixer::Rate);
    CHECK(m.idle());
    // With no speaker nothing asks for sound. What waited too long is dropped, not played late all at once.
    m.play("bell");
    m.play("snip");
    std::this_thread::sleep_for(std::chrono::milliseconds(350));
    out.assign(Mixer::Rate / 10, 1);
    m.render(out.data(), out.size());
    CHECK(m.idle() && std::all_of(out.begin(), out.end(), [](int16_t s) { return s == 0; }));
    // Muted is silent, and stays so.
    m.setMuted(true);
    m.play("bell");
    m.loop("water-loop");
    CHECK(m.idle());
    return failed != 0;
}
