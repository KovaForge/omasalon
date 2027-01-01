// Asks for a minimum processor speed while this program works. It counts only while a thread runs, so rest costs nothing.
// Call it first in main(): threads started later inherit it. Needs no rights. Where the kernel lacks it, nothing changes.
#pragma once
#include <cstdint>
#include <sys/syscall.h>
#include <unistd.h>

inline bool steadyClock(unsigned least) { // of 1024, which is full speed
    struct { uint32_t size, policy; uint64_t flags; int32_t nice; uint32_t priority; uint64_t runtime, deadline, period; uint32_t least, most; }
        a{sizeof a, 0, 0x08 | 0x10 | 0x20, 0, 0, 0, 0, 0, least, 0}; // keep policy, keep parameters, set the minimum
    return syscall(SYS_sched_setattr, 0, &a, 0) == 0;
}
