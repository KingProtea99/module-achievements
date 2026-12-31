#pragma once

#include "achievements/sim/Achievements.h"

#include "mealkit/core/Composition.h"

#include <string>
#include <string_view>
#include <vector>

// The registered system (sim/AchievementSystem.cpp, docs/index.md "Designer surface"): its achievements are the project's
// assets/achievement/*.achievement files
namespace achievements {

// What the files hold. View code reads it with runner.fileData<achievements::Files>("achievements")
struct Files {
    Book book;
    u32 numbering = 0;                 // changes when achievements or counters are numbered differently
    std::vector<std::string> names;    // achievement names
    std::vector<std::string> titles;   // per achievement: a strings key or the text
    std::vector<std::string> abouts;   // per achievement: the description
    std::vector<std::string> counters; // counter names, in the order first seen

    u32 achievement(std::string_view name) const {
        for (u32 i = 0; i < names.size(); ++i)
            if (names[i] == name) return i;
        return kNone;
    }
    u32 counter(std::string_view name) const {
        for (u32 i = 0; i < counters.size(); ++i)
            if (counters[i] == name) return i;
        return kNone;
    }
};

// Reads .achievement texts. Also usable without composition.
bool read(Files& out, const std::vector<mealkit::systems::SourceFile>& files, mealkit::systems::FileNames& names, std::vector<std::string>& errors);

// State of the registered system
MEALKIT_STRUCT(Achievements) {
    MEALKIT_FIELD(Record, record, {}, "Record");
    MEALKIT_FIELD(u32, files, 0, "Which achievement files the numbers belong to");
};

inline const Achievements* achievementsOf(const mealkit::systems::ComponentStore& parts, const char* kind = mealkit::systems::kMatchKind,
                                          u32 slot = 0) {
    return parts.find<Achievements>(kind, slot, "achievements");
}

} // namespace achievements
