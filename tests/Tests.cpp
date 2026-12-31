// Achievements module tests: loading and its problems, counting, records, saving, the registered system, the view models, the example.
#include "achievements/sim/AchievementSave.h"
#include "achievements/sim/AchievementSystem.h"
#include "achievements/view/AchievementsView.h"

#include "mealkit/core/Composition.h"
#include "mealkit/core/Hash.h"
#include "mealkit/platform/Paths.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <type_traits>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace achievements;
using mealkit::f32;
namespace sys = mealkit::systems;

static_assert(std::is_trivially_copyable_v<Record> && !mealkit::reflect::hasStringField<Record>() && !mealkit::reflect::hasStringField<Saved>());

struct NoStrings {
    bool has(const std::string&) const { return false; }
    std::string get(const std::string&) const { return {}; }
};

static bool mentions(const std::vector<std::string>& errors, const char* text) {
    for (const std::string& e : errors)
        if (e.find(text) != std::string::npos) return true;
    return false;
}

static std::string exampleText(const std::string& moduleFolder) {
    std::ifstream in(moduleFolder + "/assets/achievement/camp.achievement", std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

static void rulesAndSaving(const std::string& moduleFolder) {
    Files files;
    sys::FileNames names;
    std::vector<std::string> errors;
    CHECK(read(files, {{"achievement/camp.achievement", exampleText(moduleFolder)}}, names, errors) && errors.empty());
    CHECK(files.book.count == 4 && files.book.counters == 3 && files.counter("beaten") == 0 && names.with.size() == 6 && names.events.size() == 4);
    Record r;
    CHECK(count(r, files.book, 0, 1) == 1u && count(r, files.book, 0, 98) == 0 && progress(r, files.book, 1) == 99 && count(r, files.book, 0, 5) == 2u);
    CHECK(progress(r, files.book, 1) == 100 && best(r, files.book, 1, 7) == 0 && best(r, files.book, 1, 3) == 0 && r.value[1] == 7);
    CHECK(best(r, files.book, 1, 12) == 4u && unlock(r, files.book, 3) == 8u && unlock(r, files.book, 3) == 0 && total(r, files.book) == 4);
    CHECK(count(r, files.book, 9, 1) == 0 && unlock(r, files.book, 99) == 0 && count(r, files.book, 0, 0xFFFFFFFFu) == 0 && r.value[0] == kMaxValue);

    // Saved by name: a new achievement in front, on a counter that is already far enough, unlocks on load
    const Saved saved = save(r, files.book);
    Files more;
    CHECK(read(more, {{"achievement/a.achievement", "@format achievement 1\nachievement ten\n  counter beaten\n  goal 10\n"},
                      {"achievement/camp.achievement", exampleText(moduleFolder)}}, names, errors));
    Record back;
    CHECK(load(back, more.book, saved) == 1u && total(back, more.book) == 5 && back.value[more.counter("wave")] == 12);
    Record none;
    CHECK(load(none, more.book, Saved{}) == 0 && mealkit::reflect::hashOf(none) == mealkit::reflect::hashOf(Record{}));

    ListVm list;
    Record fresh;
    count(fresh, files.book, 0, 3);
    fill(list, fresh, files, NoStrings{});
    CHECK(list.total == "1 / 4" && list.rowsCount == 4 && list.rows[0].done && list.rows[1].amount == "3 / 100" && list.rows[3].title == "???");
    fill(list, fresh, files, NoStrings{}, 3);
    CHECK(list.rowsCount == 1);
    ToastVm toast;
    show(toast, files, NoStrings{}, "nothing", 5);
    CHECK(!toast.open);
    show(toast, files, NoStrings{}, "hunter", 2);
    CHECK(toast.open && toast.title == "Hunter");
    tick(toast);
    tick(toast);
    CHECK(!toast.open);
}

static void loading() {
    Files files;
    sys::FileNames names;
    std::vector<std::string> errors;
    const char* bad = "@format achievement 1\nachievement a\n  goal 0\nachievement b\n  hidden maybe\n";
    CHECK(!read(files, {{"achievement/bad.achievement", bad}}, names, errors) && files.book.count == 0);
    CHECK(mentions(errors, "can't read 'goal 0'") && mentions(errors, "can't read 'hidden maybe'"));
}

static void composed() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "mealkit_achievements_tests";
    fs::remove_all(dir);
    fs::create_directories(dir / "assets/achievement");
    std::ofstream(dir / "assets/achievement/a.achievement", std::ios::binary) << "@format achievement 1\nachievement two\n  counter x\n  goal 2\n";
    const std::string before = mealkit::projectRoot();
    mealkit::setProjectRoot(dir.string());

    sys::Composition composition;
    std::vector<std::string> errors;
    CHECK(sys::parseComposition("@format compose 1\nkind Match\n  use achievements\norder\n  achievements\n", "game.compose", composition, errors));
    sys::Runner runner;
    sys::ComponentStore parts;
    CHECK(runner.setup(composition, {}, parts, errors));
    for (const std::string& e : errors) std::printf("%s\n", e.c_str());
    const Achievements* a = achievementsOf(parts);
    const auto act = [&](const char* action, f32 amount, const char* with) { return runner.actMatch(parts, "achievements", action, amount, 1, with); };
    runner.clearEvents();
    CHECK(a && act("count", 1, "x") && !act("count", 1, "two") && !act("count", 0, "x") && runner.events().empty());
    CHECK(act("best", 5, "x") && !act("best", 4, "x") && runner.events().size() == 1 && std::strcmp(runner.events()[0].event.name, "two") == 0);
    CHECK(!act("unlock", 1, "two") && !act("unlock", 1, "x") && total(a->record, runner.fileData<Files>("achievements")->book) == 1);

    mealkit::setProjectRoot(before);
    fs::remove_all(dir);
}

int main() {
    rulesAndSaving(ACHIEVEMENTS_MODULE_DIR);
    loading();
    composed();
    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("achievements tests passed\n");
    return 0;
}
