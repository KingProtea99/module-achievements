# Achievements

Achievements written as text, with counters that several tiers can share, hidden ones, and progress that stays after the match.

- Version 0.1.1, engine 0.9.74 or later, requires the `sim` engine module
- State: `achievements::Record`
- Code: `sim/Achievements.h` (rules), `sim/AchievementSave.h` (saving), `sim/AchievementSystem.cpp` (registered system), `view/AchievementsView.h` (screens), `editor/Demo.cpp` (demo in the editor)

## Adding

```
tools\module.ps1 add -Project <your project> achievements
```

Copy `modules/achievements/docs/examples/camp.achievement` to your project's `assets/achievement/` and edit it.

## Writing achievements

```
@format achievement 1

achievement hunter
  title Hunter
  about Beat 100 enemies.
  counter beaten
  goal 100
```

| Line | Meaning |
|---|---|
| `counter` | What it watches (default: its own name). Several may watch one |
| `goal` | The count that unlocks it (default 1) |
| `hidden` | `true`: shown as ??? until unlocked |
| `title`, `about` | Strings keys or the text |

At most 64 achievements and 32 counters.

## Designer surface

```
kind Match
  use achievements
order
  achievements
```

| | Names |
|---|---|
| Events | `unlocked`. `from` picks an achievement |
| Actions | `count` (with a counter, amount), `best` (with a counter: raises it to the amount, never lowers), `unlock` (with an achievement) |

A flow row that counts finished quests:

```
row quest_done
when quest.completed
run achievements.count
with quests
amount 1
```

## From code

```cpp
#include "achievements/sim/Achievements.h"
MEALKIT_FIELD(achievements::Record, achievements, {}, "Achievements");

const auto fresh = achievements::count(state.achievements, files.book, files.counter("beaten"), 1); // one bit per newly unlocked
```

## Saving

```cpp
MEALKIT_FIELD(achievements::Saved, achievements, {}, "Achievements"); // in SaveData

saveData.achievements = achievements::save(record, files.book);
achievements::load(record, files.book, saveData.achievements);
```

Counters and achievements are saved by name, so files may be reordered and added to. The registered system starts empty each match: a game that keeps them loads and saves around the match itself. In multiplayer the record must be the same on every peer: send `Saved` with the match start data.

## The screens

`assets/ui/achievement_list.ui` shows 8 at a time (`fill(vm, record, files, ctx.strings, first)`); `assets/ui/achievement_toast.ui` is the unlock message (`show` when the event arrives, `tick` every tick).

## Version history

- 0.1.2: the game text in Japanese, Chinese (Simplified and Traditional), Spanish, French, German and Brazilian Portuguese (machine translated)
- 0.1.0: first version
