#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "salon.h"

// The only file that calls the game core. Every call goes through run(), which tells a crash from a refusal.
// All of it belongs to the window's thread. The one exception is mesh(): the drawing thread calls it while
// Qt holds the window's thread still.
class Core {
public:
    enum Result { Crashed = 0, Ok = 1, BadArgument = 2, BadState = 3, Nothing = 4 };
    enum Tool { Cut = 1, Colour = 2, Curl = 3, Grow = 4, Brush = 5 };

    Core();
    bool usable() const { return usable_; } // false if the library and this program do not fit together

    Result setup(const salon_Character &c);
    Result setup(const salon_Character &c, const std::vector<salon_Lock> &locks); // hair drawn as locks
    Result step(float x, float y, float radius, float dx, float dy);
    Result begin();
    Result apply(Tool tool, float x0, float y0, float x1, float y1, float radius, float amount, unsigned value);
    Result end();
    Result cancel();
    Result undo();
    Result floor(float y);
    Result crashForTest();
    // How near the hair is to a wish. Reads only.
    Result judge(const std::vector<salon_Want> &wants, salon_Verdict &out) const;

    size_t vertices(int layer) const; // 0 behind the head, 1 in front of it, 2 falling hair
    Result mesh(int layer, float scale, salon_Vertex *out, size_t count) const;

    const salon_State &state() const { return *now_; }
    bool moving() const { return now_->moving != 0; }
    bool canUndo() const { return now_->undo_count != 0; }
    int crashes() const { return crashes_; }
    const std::string &lastCrash() const { return lastCrash_; }

private:
    Result run(const std::function<int()> &call);
    Result keep(Result r);
    std::unique_ptr<salon_State> now_, good_; // good_ is the state after the last finished stroke
    bool usable_ = false;
    int crashes_ = 0;
    std::string lastCrash_;
};
