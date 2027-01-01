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

int main() {
    Core c;
    CHECK(c.usable());
    CHECK(c.step(0, 0, 0, 0, 0) == Core::BadState); // before setup
    const salon_Character who{0, -4, 112, 136, 410, 92, 9, 372, 0.25f, 0x4a3028, 130, 170, 7, 0.42f, 0.98f, 1.15f, 0.22f, 0.35f, 0.5f};
    CHECK(c.setup(who) == Core::Ok);
    CHECK(c.vertices(0) == 130 * 124 && c.vertices(1) == 170 * 124 && c.vertices(2) == 192 * 32);
    CHECK(c.vertices(1) < 65536); // 16 bit indices in the window

    std::vector<salon_Vertex> v[3];
    for (int i = 0; i < 3; i++) v[i].resize(c.vertices(i));
    CHECK(c.mesh(0, 1, v[0].data(), v[0].size() - 1) == Core::BadArgument);

    std::vector<double> sim, draw;
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < 600; i++) {
        const float x = float(i % 120 - 60) * 3, y = 60;
        if (i == 200) {
            CHECK(c.begin() == Core::Ok);
            CHECK(c.apply(Core::Cut, 70, 120, 200, 120, 12, 1, 0) == Core::Ok);
            CHECK(c.end() == Core::Ok);
            CHECK(c.canUndo());
        }
        if (i == 300) { // the three brushes, in one stroke
            CHECK(c.begin() == Core::Ok);
            CHECK(c.apply(Core::Colour, -150, 60, 0, -120, 34, 0.5f, 0x4f9fd6) == Core::Ok);
            CHECK(c.apply(Core::Curl, -150, 60, -100, 200, 34, 0.5f, 0) == Core::Ok);
            CHECK(c.apply(Core::Grow, 70, 130, 200, 130, 34, 1, 0) == Core::Ok);
            CHECK(c.end() == Core::Ok);
        }
        const double a = ms();
        CHECK(c.step(x, y, 50, 3, 1) == Core::Ok);
        const double b = ms();
        for (int l = 0; l < 3; l++) CHECK(c.mesh(l, 2, v[l].data(), v[l].size()) == Core::Ok);
        sim.push_back(b - a);
        draw.push_back(ms() - b);
        if (i % 50 == 0) {
            h = sum(c.state().point, sizeof c.state().point, h);
            for (auto &m : v) h = sum(m.data(), m.size() * sizeof m[0], h);
        }
    }
    bool finite = true;
    for (auto &m : v) for (auto &p : m) finite = finite && std::isfinite(p.x) && std::isfinite(p.y);
    CHECK(finite);

    // A crash must look like a crash, and the look must be the last good one afterwards.
    const float length = c.state().look.length[0];
    CHECK(c.crashForTest() == Core::Crashed);
    CHECK(c.crashes() == 1 && !c.lastCrash().empty());
    CHECK(c.state().look.length[0] == length);
    CHECK(c.step(0, 0, 0, 0, 0) == Core::Ok);
    CHECK(c.floor(420) == Core::Ok);
    CHECK(c.undo() == Core::Ok);
    CHECK(c.undo() == Core::Ok);
    CHECK(c.undo() == Core::Nothing);

    std::sort(sim.begin(), sim.end());
    std::sort(draw.begin(), draw.end());
    std::printf("step p50 %.3f p95 %.3f ms, mesh p50 %.3f p95 %.3f ms, state %zu KB, checksum %016llx\n",
                sim[300], sim[570], draw[300], draw[570], sizeof(salon_State) / 1024, (unsigned long long)h);
    // The same on x86_64 and aarch64. A change of the hair rules changes it: check both, then put the new one here.
    const uint64_t want = 0xd0ae9891ccb599e2ull;
    if (h != want) { std::printf("FAILED: checksum is not %016llx\n", (unsigned long long)want); failed++; }
    return failed != 0;
}
