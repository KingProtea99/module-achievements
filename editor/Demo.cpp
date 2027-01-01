// Counters that unlock achievements, with the notice a game would show.
#include "achievements/sim/Achievements.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::u32;
using mealkit::u64;
using namespace achievements;

enum Counter : u32 { kKills, kGold, kWave, kCounters };
struct Goal { const char* title; const char* about; u32 counter, goal; bool hidden; };
constexpr Goal kGoals[] = {{"First blood", "Beat an enemy", kKills, 1, false}, {"Hunter", "Beat 5 enemies", kKills, 5, false},
                           {"Deep pockets", "Pick up 100 gold", kGold, 100, false}, {"Survivor", "Reach wave 3", kWave, 3, false},
                           {"Still standing", "Reach wave 5", kWave, 5, true}};

Book demoBook() {
    Book book;
    book.counters = kCounters;
    for (const Goal& g : kGoals) book.achievement[book.count++] = {book.count + 1u, g.counter, g.goal, g.hidden};
    return book;
}

} // namespace

MEALKIT_MODULE_DEMO(achievements_demo, "achievements", "Play a little and unlock achievements") {
    static mealkit::editor::ModuleDemo demo(10.0f);
    static Book book = demoBook();
    static Record record;
    static u32 wave = 0, toast = 0, toastUntil = 0;

    const u32 steps = demo.begin(window, "Counts what happens and unlocks achievements when a goal is reached. The list is text files.");
    if (demo.restarted()) {
        record = {};
        wave = 0;
        toastUntil = 0;
    }
    for (u32 i = 0; i < steps; ++i) demo.nextTick();
    const auto tell = [&](u64 fresh) {
        for (u32 i = 0; i < book.count; ++i)
            if ((fresh >> i) & 1u) {
                demo.event("unlocked: %s", kGoals[i].title);
                toast = i;
                toastUntil = demo.tick() + 25;
            }
    };

    demo.beginMain();
    if (demo.tick() < toastUntil) {
        char words[96];
        std::snprintf(words, sizeof(words), "Achievement unlocked: %s", kGoals[toast].title);
        demo.bar(1.0f, words, ImGui::GetFontSize() * 2.2f);
    } else {
        ImGui::Dummy(ImVec2(0.0f, ImGui::GetFontSize() * 2.2f));
    }
    char words[96];
    std::snprintf(words, sizeof(words), "%u of %u unlocked", total(record, book), book.count);
    demo.section(words);
    for (u32 i = 0; i < book.count; ++i) {
        const Goal& g = kGoals[i];
        const bool done = unlocked(record, i), secret = g.hidden && !done;
        if (done) ImGui::TextUnformatted(g.title);
        else ImGui::TextDisabled("%s", secret ? "???" : g.title);
        ImGui::SameLine(ImGui::GetFontSize() * 9.0f);
        ImGui::TextDisabled("%s", secret ? "A secret" : g.about);
        std::snprintf(words, sizeof(words), secret ? "?" : "%u / %u", progress(record, book, i), g.goal);
        demo.bar(secret ? 0.0f : static_cast<float>(progress(record, book, i)) / static_cast<float>(g.goal), words);
    }
    demo.endMain();

    demo.beginSide();
    demo.section("Do something");
    if (demo.button("Beat an enemy", -FLT_MIN)) tell(count(record, book, kKills, 1));
    if (demo.button("Pick up 25 gold", -FLT_MIN)) tell(count(record, book, kGold, 25));
    if (demo.button("Next wave", -FLT_MIN)) tell(best(record, book, kWave, ++wave));
    demo.endSide();

    demo.lookFor({{"Beat an enemy", "The first achievement unlocks at once."}, {"Reach wave 5", "A hidden achievement shows its name only now."}});
    demo.events();
    demo.code("const u64 fresh = achievements::count(slot.record, book, kills, 1); // one bit per new achievement");
}
