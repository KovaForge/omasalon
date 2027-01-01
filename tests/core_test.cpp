// The C interface as the window sees it: sizes, results, a crash in the core, and the same hair on every processor.
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <algorithm>
#include "core.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failed++; } } while (0)

static uint64_t sum(const void *p, size_t n, uint64_t h) {
    for (size_t i = 0; i < n; i++) h = (h ^ static_cast<const uint8_t *>(p)[i]) * 1099511628211ull;
    return h;
}
static double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Locks of a long cut, from the crown down over the ears and the back. The same numbers on every processor:
// nothing here is worked out with the C++ maths library.
static std::vector<salon_Lock> hairdo() {
    const float way[12][2] = {{1, 0}, {0.866f, 0.5f}, {0.5f, 0.866f}, {0, 1}, {-0.5f, 0.866f}, {-0.866f, 0.5f},
                              {-1, 0}, {-0.866f, -0.5f}, {-0.5f, -0.866f}, {0, -1}, {0.5f, -0.866f}, {0.866f, -0.5f}};
    std::vector<salon_Lock> out;
    for (const auto &w : way) {
        salon_Lock l{60, 0, 9, 0, {}};
        const float out_[3] = {10, 100, 125}, down[3] = {112, 40, -110};
        for (int k = 0; k < 3; k++) {
            const float side = float(k - 1) * 22;
            for (int row = 0; row < 3; row++)
                l.p[row * 3 + k] = {w[0] * out_[row] - w[1] * side, down[row], w[1] * out_[row] + w[0] * side};
        }
        out.push_back(l);
    }
    return out;
}

// What the finger does on a screen of 1080 by 810, seen from straight in front.
static salon_Reach touch(float x0, float y0, float x1, float y1, float radius) {
    return {{0, 0, 1600}, {x0, y0, 0}, {x1, y1, 0}, radius};
}

int main() {
    Core c;
    CHECK(c.usable());
    const salon_Reach none = touch(0, 0, 0, 0, 0);
    CHECK(c.step(none) == Core::BadState); // before setup
    const salon_Character who{{0, 0, 0, 99, 104, 96}, {0, -110, -8, 38, 50, 38}, {0, -210, -17, 145, 71, 79},
                              -430, 0x4a3028, 0};
    CHECK(c.setup(who, hairdo()) == Core::Ok);
    CHECK(c.state().strands == 720);
    CHECK(c.vertices(false) == 720 * Core::Rows * 2 && c.vertices(true) == Core::Pieces * Core::PieceRows * 2);

    std::vector<salon_Vertex> v[2] = {std::vector<salon_Vertex>(c.vertices(false)), std::vector<salon_Vertex>(c.vertices(true))};
    CHECK(c.mesh(false, v[0].data(), v[0].size() - 1) == Core::BadArgument);

    std::vector<double> sim, draw;
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < 600; i++) {
        const float x = float(i % 120 - 60) * 3, y = -60;
        if (i == 200) {
            CHECK(c.begin() == Core::Ok);
            CHECK(c.apply(Core::Cut, touch(-170, -40, 170, -40, 9), 1, 0) == Core::Ok);
            CHECK(c.end() == Core::Ok);
            CHECK(c.canUndo());
        }
        if (i == 300) { // the three brushes, in one stroke
            CHECK(c.begin() == Core::Ok);
            CHECK(c.apply(Core::Colour, touch(-130, 20, 0, 110, 34), 0.5f, 0x4f9fd6) == Core::Ok);
            CHECK(c.apply(Core::Curl, touch(-130, 20, -100, -20, 34), 0.5f, 0) == Core::Ok);
            CHECK(c.apply(Core::Grow, touch(60, 60, 130, -20, 34), 1, 0) == Core::Ok);
            CHECK(c.end() == Core::Ok);
        }
        const double a = ms();
        CHECK(c.step(touch(x, y, x + 3, y + 1, 50)) == Core::Ok);
        const double b = ms();
        for (int l = 0; l < 2; l++) CHECK(c.mesh(l != 0, v[l].data(), v[l].size()) == Core::Ok);
        sim.push_back(b - a);
        draw.push_back(ms() - b);
        if (i % 50 == 0) {
            h = sum(c.state().point, sizeof c.state().point, h);
            for (auto &m : v) h = sum(m.data(), m.size() * sizeof m[0], h);
        }
    }
    bool finite = true;
    for (auto &m : v) for (auto &p : m) finite = finite && std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
    CHECK(finite);

    // Round ends: a coil takes one colour from its strands, which the straight cut above never asks for. At rest,
    // dyed and cut.
    {
        std::vector<salon_Lock> round = hairdo();
        for (salon_Lock &l : round) l.round = 1;
        Core r;
        CHECK(r.setup(who, round) == Core::Ok);
        std::vector<salon_Vertex> m(r.vertices(false));
        uint64_t k = 1469598103934665603ull;
        const auto add = [&] {
            CHECK(r.mesh(false, m.data(), m.size()) == Core::Ok);
            k = sum(m.data(), m.size() * sizeof m[0], k);
        };
        add();
        CHECK(r.begin() == Core::Ok);
        CHECK(r.apply(Core::Colour, touch(-130, 20, 0, 110, 34), 0.5f, 0x4f9fd6) == Core::Ok);
        CHECK(r.end() == Core::Ok);
        add();
        CHECK(r.begin() == Core::Ok);
        CHECK(r.apply(Core::Cut, touch(-170, -40, 170, -40, 9), 1, 0) == Core::Ok);
        CHECK(r.end() == Core::Ok);
        add();
        std::printf("round checksum %016llx\n", (unsigned long long)k);
        CHECK(k == 0xbfd99cb5fab48e3bull);
    }

    // A crash must look like a crash, and the look must be the last good one afterwards.
    const float length = c.state().look.length[0];
    CHECK(c.crashForTest() == Core::Crashed);
    CHECK(c.crashes() == 1 && !c.lastCrash().empty());
    CHECK(c.state().look.length[0] == length);
    CHECK(c.step(none) == Core::Ok);
    CHECK(c.floor(-420) == Core::Ok);
    CHECK(c.undo() == Core::Ok);
    CHECK(c.undo() == Core::Ok);
    CHECK(c.undo() == Core::Nothing);

    std::sort(sim.begin(), sim.end());
    std::sort(draw.begin(), draw.end());
    std::printf("step p50 %.3f p95 %.3f ms, mesh p50 %.3f p95 %.3f ms, state %zu KB, checksum %016llx\n",
                sim[300], sim[570], draw[300], draw[570], sizeof(salon_State) / 1024, (unsigned long long)h);
    // The same on x86_64 and aarch64. A change of the hair rules changes it: check both, then put the new one here.
    const uint64_t want = 0x04760f93814a53acull;
    if (h != want) { std::printf("FAILED: checksum is not %016llx\n", (unsigned long long)want); failed++; }
    return failed != 0;
}
