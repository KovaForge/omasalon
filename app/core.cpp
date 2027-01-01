#include "core.h"

Core::Core() : now_(std::make_unique<salon_State>()), good_(std::make_unique<salon_State>()) {
    salon_Limits l{};
    usable_ = salon_limits(&l) == Ok && l.api == 7
        && l.strands * sizeof(float) == sizeof now_->look.length
        && l.strands * l.points * sizeof(salon_Point) == sizeof now_->point
        && l.pieces * sizeof(salon_Piece) == sizeof now_->piece
        && l.rows == 31 && l.row_verts == 4 && l.piece_rows == 8;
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

Core::Result Core::setup(const salon_Character &c) { return keep(run([&] { return salon_setup(now_.get(), &c); })); }
Core::Result Core::setup(const salon_Character &c, const std::vector<salon_Lock> &locks) {
    return keep(run([&] { return salon_setup_locks(now_.get(), &c, locks.data(), locks.size()); }));
}
Core::Result Core::step(float x, float y, float radius, float dx, float dy) { return run([&] { return salon_step(now_.get(), x, y, radius, dx, dy); }); }
Core::Result Core::begin() { return run([&] { return salon_begin(now_.get()); }); }
Core::Result Core::apply(Tool t, float x0, float y0, float x1, float y1, float radius, float amount, unsigned value) {
    return run([&] { return salon_apply(now_.get(), t, x0, y0, x1, y1, radius, amount, value); });
}
Core::Result Core::end() { return keep(run([&] { return salon_end(now_.get()); })); }
Core::Result Core::cancel() { return run([&] { return salon_cancel(now_.get()); }); }
Core::Result Core::undo() { return keep(run([&] { return salon_undo(now_.get()); })); }
Core::Result Core::floor(float y) { // in the middle of a stroke the state is not yet one to go back to
    const Result r = run([&] { return salon_floor(now_.get(), y); });
    return now_->stroke ? r : keep(r);
}
Core::Result Core::judge(const std::vector<salon_Want> &wants, salon_Verdict &out) const {
    const int r = salon_judge(now_.get(), wants.data(), wants.size(), &out);
    return salon_last_trap_code() == 0 ? Result(r) : Crashed;
}
Core::Result Core::crashForTest() { return run([&] { return salon_crash_for_test(now_.get()); }); }

size_t Core::vertices(int layer) const {
    const size_t strand = 31 * 4;
    return layer == 0 ? now_->back * strand : layer == 1 ? (now_->strands - now_->back) * strand : sizeof now_->piece / sizeof(salon_Piece) * 8 * 4;
}

// Reads only, so a crash here loses a picture and nothing else.
Core::Result Core::mesh(int layer, float scale, salon_Vertex *out, size_t count) const {
    const int r = layer == 2 ? salon_mesh_pieces(now_.get(), scale, out, count) : salon_mesh(now_.get(), unsigned(layer), scale, out, count);
    return salon_last_trap_code() == 0 ? Result(r) : Crashed;
}
