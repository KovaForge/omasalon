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

    Result setup(const salon_Character &c, const std::vector<salon_Lock> &locks);
    Result step(const salon_Reach &reach);
    Result begin();
    Result apply(Tool tool, const salon_Reach &reach, float amount, unsigned value);
    Result end();
    Result cancel();
    Result undo();
    // The look of an earlier visit, right after setup(), and back to the first one.
    Result restore(const salon_Look &look);
    Result fresh();
    // The look after the last finished stroke: the only one that may be saved. See docs/CORE_API.md, rule 3.
    const salon_Look &kept() const { return good_->look; }
    bool altered() const; // no longer the hair the character first arrived with
    Result floor(float y);
    Result crashForTest();
    // How near the hair is to a wish. Reads only.
    Result judge(const std::vector<salon_Want> &wants, salon_Verdict &out) const;

    static constexpr int Rows = 24, PieceRows = 8, Pieces = 192;
    size_t vertices(bool pieces) const; // the strands, or the cut hair
    Result mesh(bool pieces, salon_Vertex *out, size_t count) const;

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
