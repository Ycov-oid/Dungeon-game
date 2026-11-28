# Aether Descent: A Dungeon Crawler

A dungeon RPG set in the war-torn world of Amos. You are a victim of 147 years of war, descending through five dungeon floors to claim the legendary **Aether Core**. Fight monsters, gather materials, brew potions, and face bosses that test your brain as much as your blade.

The game comes in two versions that share the same rules:

| Version | Folder | Built with | Play it |
|---|---|---|---|
| Console game | `Dungeon/` | C (Windows console) | Compile and run |
| Web UI | `ui/` | HTML, CSS, JavaScript | Open `ui/index.html` in a browser |

## Features

- **Five dungeon floors**, each with three monster encounters followed by a boss
- **Puzzle bosses**: attacking means solving a problem before the timer runs out
- **Crafting system** with 12 recipes: healing, strength, stun, return, aroma and intelligence
- **Leveling**: gain XP, raise your max HP, restore health at the chapel
- **Monster Aroma**: make a floor tougher in exchange for bigger rewards
- **Save and resume**

## The Bosses

| Floor | Boss | Puzzle | Time |
|---|---|---|---|
| 1 | Geometry Gate | Area of a rectangle | 10 s |
| 2 | Physics Archer | Distance, speed and time | 10 s |
| 3 | The Bridge of Pythagoras | Hypotenuse calculation | 10 s |
| 4 | The Heavy Boulder | Force, mass and acceleration (F = ma) | 10 s |
| 5 | M.A.D.Z | Type a random 10-character signature | 8 s |

A wrong answer or a timeout means the boss hits you. An Intelligence Potion reveals the answer to the next puzzle.

## Running the Console Game

Requires Windows and a C compiler such as MinGW `gcc`.

```
gcc Dungeon/Dungeon.c -o Dungeon/Dungeon.exe -lm
Dungeon/Dungeon.exe
```

Use the arrow keys and Enter in the menus. Progress is saved to `savegame.dat`.

## Running the Web UI

No install and no server needed. Open `ui/index.html` in any modern browser. Progress is saved in the browser's local storage. Fonts load from Google Fonts, so the first load needs an internet connection.

In combat, press `1` to strike, `2` to flee and `3` to open the satchel.

## Project Structure

```
Dungeon-game/
├─ Dungeon/      C console version
├─ ui/           Web version (index.html)
├─ .gitignore
└─ README.md
```

## Notes

- The web UI is a separate implementation of the same rules, so it does not need the C program to run.
- Loot tables and crafting recipes in the web version were rebalanced so each material is reachable and every recipe is craftable.
