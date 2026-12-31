// Registers achievements for module composition (docs/index.md "Designer surface")
#include "achievements/sim/AchievementSystem.h"

#include "mealkit/core/Hash.h"
#include "mealkit/core/SystemRegistry.h"
#include "mealkit/core/TextFormat.h"

namespace achievements {

using mealkit::f32;
using mealkit::systems::Components;
using mealkit::systems::Context;
using mealkit::systems::FileNames;
using mealkit::systems::kNoObject;
using mealkit::systems::SourceFile;

namespace {

inline constexpr mealkit::text::Format kFormat{"achievement", 1};

enum Event : u32 { kUnlocked };
enum Action : u32 { kCount, kBest, kUnlock };

bool number(const std::string& text, u32& out) {
    u64 value = 0;
    if (text.empty()) return false;
    for (const char c : text) {
        if (c < '0' || c > '9') return false;
        value = value * 10 + static_cast<u64>(c - '0');
        if (value > kMaxValue) return false;
    }
    out = static_cast<u32>(value);
    return true;
}

} // namespace

bool read(Files& out, const std::vector<SourceFile>& files, FileNames& names, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    out = {};
    for (const SourceFile& f : files) {
        std::vector<mealkit::text::Block> blocks;
        mealkit::text::readBlocks(f.text, kFormat, f.asset, "achievement", blocks, errors);
        for (const mealkit::text::Block& b : blocks) {
            const std::string where = f.asset + "(" + std::to_string(b.line) + "): ";
            if (out.achievement(b.name) != kNone) {
                errors.push_back(where + "another file has an achievement '" + b.name + "' too");
                continue;
            }
            if (out.book.count >= kMaxAchievements) {
                errors.push_back(where + "more than " + std::to_string(kMaxAchievements) + " achievements");
                continue;
            }
            Def def;
            def.key = mealkit::fnv1a(b.name.c_str());
            std::string title = b.name, about, counter = b.name;
            for (const auto& [key, value] : b.fields) {
                if (key == "title") title = value;
                else if (key == "about") about = value;
                else if (key == "counter") counter = value;
                else if (key == "goal" && number(value, def.goal) && def.goal) continue;
                else if (key == "hidden" && (value == "true" || value == "false")) def.hidden = value == "true";
                else errors.push_back(where + "can't read '" + key + " " + value + "'");
            }
            def.counter = out.counter(counter);
            if (def.counter == kNone) {
                if (out.counters.size() >= kMaxCounters) {
                    errors.push_back(where + "more than " + std::to_string(kMaxCounters) + " counters");
                    continue;
                }
                def.counter = static_cast<u32>(out.counters.size());
                out.book.counterKey[def.counter] = mealkit::fnv1a(counter.c_str());
                out.counters.push_back(counter);
            }
            out.book.achievement[out.book.count++] = def;
            out.names.push_back(b.name);
            out.titles.push_back(title);
            out.abouts.push_back(about);
        }
    }
    out.book.counters = static_cast<u32>(out.counters.size());
    if (errors.size() != before) out = {}; // a broken set has no achievements rather than half of them
    mealkit::Hasher h;
    for (const std::string& n : out.names) h.bytes(n.data(), n.size() + 1);
    h.bytes("|", 1);
    for (const std::string& n : out.counters) h.bytes(n.data(), n.size() + 1);
    out.numbering = static_cast<u32>(h.value ^ (h.value >> 32));
    // "count" and "best" name a counter, "unlock" an achievement; a name that is both is listed once
    names.with = out.names;
    for (const std::string& c : out.counters)
        if (out.achievement(c) == kNone) names.with.push_back(c);
    names.events = out.names;
    return errors.size() == before;
}

namespace {

void report(Context& c, u32 slot, const Files& files, u64 fresh) {
    for (u32 i = 0; i < files.book.count; ++i)
        if ((fresh >> i) & 1u) c.emit(kUnlocked, slot, kNoObject, 1.0f, files.names[i].c_str());
}

void attach(Context& c, Achievements& a, u32) {
    a = {};
    a.files = c.dataAs<Files>().numbering;
}

// Files edited while the match runs (solo play) are numbered differently: the record starts over
void follow(Context& c, Achievements& a, u32 slot) {
    if (a.files != c.dataAs<Files>().numbering) attach(c, a, slot);
}

void stepAll(Context& c, Components<Achievements> all) {
    all.forEach([&](Achievements& a, u32 slot) { follow(c, a, slot); });
}

// Context::name: a counter (count, best) or an achievement (unlock)
bool act(Context& c, Achievements& a, u32 slot, u32 action, f32 amount) {
    const Files& files = c.dataAs<Files>();
    follow(c, a, slot);
    if (!c.name) return false;
    if (action == kUnlock) {
        const u64 fresh = unlock(a.record, files.book, files.achievement(c.name));
        report(c, slot, files, fresh);
        return fresh != 0;
    }
    const u32 counter = files.counter(c.name);
    if (counter == kNone || !(amount >= 1.0f && amount < 1e9f)) return false; // const-ok: above any count, below u32
    const u32 n = static_cast<u32>(amount);
    const u32 was = a.record.value[counter];
    if (action == kCount) report(c, slot, files, count(a.record, files.book, counter, n));
    else report(c, slot, files, best(a.record, files.book, counter, n));
    return a.record.value[counter] != was;
}

} // namespace

MEALKIT_SYSTEM(achievements, "achievements") {
    system.component<Achievements>();
    system.files<Files, &read>("achievement", ".achievement");
    system.events = {"unlocked"};
    system.actions = {"count", "best", "unlock"};
    system.named = {"count", "best", "unlock"};
    system.onInit<Achievements, &attach>();
    system.onStep<Achievements, &stepAll>();
    system.onAct<Achievements, &act>();
}

} // namespace achievements
