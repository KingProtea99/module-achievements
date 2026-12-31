#pragma once

#include "mealkit/core/Hash.h"
#include "mealkit/core/Reflect.h"

// Achievements (docs/index.md): counters, and achievements that unlock when their counter reaches a goal. Several achievements
// can watch one counter (10, 100 and 1000 kills). The list is the Book (from the .achievement files, not state). The state
// (Record) is integers only, so it hashes, snapshots and rolls back like any other field.
namespace achievements {

using mealkit::u32;
using mealkit::u64;
using mealkit::u8;

inline constexpr u32 kMaxAchievements = 64;
inline constexpr u32 kMaxCounters = 32;
inline constexpr u32 kMaxValue = 999999999u;
inline constexpr u32 kNone = 0xFFFFFFFFu;

struct Def {
    u64 key = 0; // of the name: finds it again in a save after the files changed
    u32 counter = 0;
    u32 goal = 1;
    bool hidden = false;
};

struct Book {
    Def achievement[kMaxAchievements];
    u64 counterKey[kMaxCounters] = {};
    u32 count = 0;
    u32 counters = 0;
};

MEALKIT_STRUCT(Record) {
    MEALKIT_ARRAY(u32, kMaxCounters, value, "Counters");
    MEALKIT_FIELD(u64, unlocked, 0, "Unlocked, one bit per achievement");
};

// What one call unlocked, as bits
inline bool unlocked(const Record& r, u32 achievement) { return achievement < kMaxAchievements && (r.unlocked >> achievement) & 1u; }

// Unlocks everything whose counter has reached its goal and returns the new ones as bits
inline u64 check(Record& r, const Book& book) {
    u64 fresh = 0;
    for (u32 i = 0; i < book.count; ++i)
        if (!unlocked(r, i) && r.value[book.achievement[i].counter] >= book.achievement[i].goal) fresh |= u64{1} << i;
    r.unlocked |= fresh;
    return fresh;
}

// Adds to a counter, for things that pile up: enemies beaten, metres driven
inline u64 count(Record& r, const Book& book, u32 counter, u32 amount) {
    if (counter >= book.counters || !amount) return 0;
    const u32 room = kMaxValue - r.value[counter];
    r.value[counter] += amount < room ? amount : room;
    return check(r, book);
}

// Raises a counter to a value and never lowers it, for records: longest streak, highest wave
inline u64 best(Record& r, const Book& book, u32 counter, u32 value) {
    if (counter >= book.counters || value <= r.value[counter]) return 0;
    r.value[counter] = value < kMaxValue ? value : kMaxValue;
    return check(r, book);
}

// Unlocks one by itself, whatever its counter says
inline u64 unlock(Record& r, const Book& book, u32 achievement) {
    if (achievement >= book.count || unlocked(r, achievement)) return 0;
    r.unlocked |= u64{1} << achievement;
    return u64{1} << achievement;
}

// How far one is, up to its goal
inline u32 progress(const Record& r, const Book& book, u32 achievement) {
    if (achievement >= book.count) return 0;
    const Def& d = book.achievement[achievement];
    const u32 value = r.value[d.counter];
    return unlocked(r, achievement) || value > d.goal ? d.goal : value;
}

inline u32 total(const Record& r, const Book& book) {
    u32 n = 0;
    for (u32 i = 0; i < book.count; ++i) n += unlocked(r, i) ? 1u : 0u;
    return n;
}

} // namespace achievements
