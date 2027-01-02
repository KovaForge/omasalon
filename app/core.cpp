#include "core.h"
#include <cstring>

Core::Core() : now_(std::make_unique<salon_State>()), good_(std::make_unique<salon_State>()) {
    salon_Limits l{};
    usable_ = salon_limits(&l) == Ok && l.api == 10
        && l.strands * sizeof(float) == sizeof now_->look.length
        && l.strands * l.points * sizeof(salon_Point) == sizeof now_->point
        && l.pieces * sizeof(salon_Piece) == sizeof now_->piece
        && l.rows == Rows && l.row_verts == 2 && l.piece_rows == PieceRows && l.pieces == Pieces;
}

// A crash skips the rest of the call, so the state may be half changed: go back to the last good one.
Core::Result Core::run(const std::function<int()> &call) {
    const int r = call();
    if (salon_last_trap_code() == 0 && r != Crashed)
        return Result(r);
    crashes_++;
    const char *m = salon_last_trap_msg();
    lastCrash_ = m ? m : "unknown";
    *now_ = *good_;
    return Crashed;
}

Core::Result Core::keep(Result r) {
    if (r == Ok)
        *good_ = *now_;
    return r;
}

Core::Result Core::setup(const salon_Character &c, const std::vector<salon_Lock> &locks) {
    return keep(run([&] { return salon_setup(now_.get(), &c, locks.data(), locks.size()); }));
}
Core::Result Core::step(const salon_Reach &r) { return run([&] { return salon_step(now_.get(), &r); }); }
Core::Result Core::begin() { return run([&] { return salon_begin(now_.get()); }); }
Core::Result Core::apply(Tool t, const salon_Reach &r, float amount, unsigned value) {
    return run([&] { return salon_apply(now_.get(), t, &r, amount, value); });
}
Core::Result Core::end() { return keep(run([&] { return salon_end(now_.get()); })); }
Core::Result Core::cancel() { return run([&] { return salon_cancel(now_.get()); }); }
Core::Result Core::undo() { return keep(run([&] { return salon_undo(now_.get()); })); }
Core::Result Core::restore(const salon_Look &look) { return keep(run([&] { return salon_restore(now_.get(), &look); })); }
Core::Result Core::fresh() { return keep(run([&] { return salon_fresh(now_.get()); })); }

bool Core::altered() const {
    const salon_State &s = *now_;
    return std::memcmp(s.look.length, s.first.length, s.strands * sizeof s.look.length[0]) != 0
        || std::memcmp(s.look.style, s.first.style, s.strands * 16 * sizeof s.look.style[0]) != 0;
}
Core::Result Core::floor(float y) { // in the middle of a stroke the state is not yet one to go back to
    const Result r = run([&] { return salon_floor(now_.get(), y); });
    return now_->stroke ? r : keep(r);
}
Core::Result Core::judge(const std::vector<salon_Want> &wants, salon_Verdict &out) const {
    const int r = salon_judge(now_.get(), wants.data(), wants.size(), &out);
    return salon_last_trap_code() == 0 ? Result(r) : Crashed;
}
Core::Result Core::crashForTest() { return run([&] { return salon_crash_for_test(now_.get()); }); }

size_t Core::vertices(bool pieces) const { return pieces ? size_t(Pieces) * PieceRows * 2 : size_t(now_->strands) * Rows * 2; }

// Reads only, so a crash here loses a picture and nothing else.
Core::Result Core::mesh(bool pieces, salon_Vertex *out, size_t count) const {
    const int r = pieces ? salon_mesh_pieces(now_.get(), out, count) : salon_mesh(now_.get(), out, count);
    return salon_last_trap_code() == 0 ? Result(r) : Crashed;
}
