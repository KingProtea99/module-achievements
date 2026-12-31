#pragma once

#include "achievements/sim/AchievementSystem.h"

#include <string>

// View models for the list (assets/ui/achievement_list.ui) and the unlock message (assets/ui/achievement_toast.ui).
// Each shows a page of the list; a game with more achievements than fit moves `first`.
namespace achievements {

inline constexpr u32 kRows = 8;

MEALKIT_STRUCT(RowVm) {
    MEALKIT_FIELD(std::string, title, {}, "Title");
    MEALKIT_FIELD(std::string, about, {}, "Description");
    MEALKIT_FIELD(bool, described, false, "Has a description to show");
    MEALKIT_FIELD(std::string, amount, {}, "Progress, \"3 / 10\" (empty when done or the goal is 1)");
    MEALKIT_FIELD(bool, done, false, "Unlocked");
};

MEALKIT_VIEWMODEL(ListVm) {
    MEALKIT_FIELD(bool, open, false, "The list is shown");
    MEALKIT_FIELD(std::string, total, {}, "\"3 / 12\"");
    MEALKIT_LIST(RowVm, rows, kRows, "Achievements");
};

MEALKIT_VIEWMODEL(ToastVm) {
    MEALKIT_FIELD(bool, open, false, "A message is shown");
    MEALKIT_FIELD(std::string, title, {}, "What was unlocked");
    MEALKIT_FIELD(u32, ticksLeft, 0, "Time left on screen");
};

// The strings file line of a key when there is one, otherwise the text itself. `strings` has has(key) and get(key).
template <class Strings>
inline std::string textOf(const Strings& strings, const std::string& key) {
    if (strings.has(key)) return std::string(strings.get(key));
    return key;
}

// A hidden achievement shows as "???" until it is unlocked
template <class Strings>
inline void fill(ListVm& vm, const Record& record, const Files& files, const Strings& strings, u32 first = 0) {
    vm.total = std::to_string(total(record, files.book)) + " / " + std::to_string(files.book.count);
    vm.rowsCount = 0;
    for (u32 i = first; i < files.book.count && vm.rowsCount < kRows; ++i) {
        const Def& d = files.book.achievement[i];
        RowVm& row = vm.rows[vm.rowsCount++];
        row.done = unlocked(record, i);
        const bool secret = d.hidden && !row.done;
        row.title = secret ? "???" : textOf(strings, files.titles[i]);
        row.about = secret || files.abouts[i].empty() ? std::string() : textOf(strings, files.abouts[i]);
        row.described = !row.about.empty();
        row.amount = secret || row.done || d.goal <= 1 ? std::string() : std::to_string(progress(record, files.book, i)) + " / " + std::to_string(d.goal);
    }
}

// Call when an "unlocked" event arrives (name is the achievement), then tick() every frame tick until it closes
template <class Strings>
inline void show(ToastVm& vm, const Files& files, const Strings& strings, std::string_view name, u32 ticks) {
    const u32 i = files.achievement(name);
    if (i == kNone) return;
    vm.open = true;
    vm.title = textOf(strings, files.titles[i]);
    vm.ticksLeft = ticks;
}

inline void tick(ToastVm& vm) {
    if (vm.ticksLeft) --vm.ticksLeft;
    if (!vm.ticksLeft) vm.open = false;
}

} // namespace achievements
