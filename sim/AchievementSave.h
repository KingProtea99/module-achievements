#pragma once

#include "achievements/sim/Achievements.h"

// Keeping achievements between matches (docs/index.md "Saving"). Saved is a field for the game's SaveData. Counters and
// achievements are found again by name, so the files may be reordered and added to between versions of the game.
namespace achievements {

MEALKIT_STRUCT(Saved) {
    MEALKIT_ARRAY(u64, kMaxCounters, counter, "Counter names");
    MEALKIT_ARRAY(u32, kMaxCounters, value, "Counter values");
    MEALKIT_ARRAY(u64, kMaxAchievements, unlocked, "Unlocked achievements (0: unused)");
};

inline Saved save(const Record& r, const Book& book) {
    Saved out;
    for (u32 c = 0; c < book.counters; ++c) {
        out.counter[c] = book.counterKey[c];
        out.value[c] = r.value[c];
    }
    u32 n = 0;
    for (u32 i = 0; i < book.count; ++i)
        if (unlocked(r, i)) out.unlocked[n++] = book.achievement[i].key;
    return out;
}

// Replaces the record. Returns what unlocks on top of the save: achievements added later whose counter is already far enough.
inline u64 load(Record& r, const Book& book, const Saved& saved) {
    r = {};
    for (u32 c = 0; c < book.counters; ++c)
        for (u32 s = 0; s < kMaxCounters; ++s)
            if (saved.counter[s] && saved.counter[s] == book.counterKey[c]) r.value[c] = saved.value[s] < kMaxValue ? saved.value[s] : kMaxValue;
    for (u32 i = 0; i < book.count; ++i)
        for (const u64 key : saved.unlocked)
            if (key && key == book.achievement[i].key) r.unlocked |= u64{1} << i;
    return check(r, book);
}

} // namespace achievements
