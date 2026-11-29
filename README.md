# Aether Descent: A Dungeon Crawler

A dungeon RPG set in the war-torn world of Amos. You are a victim of 147 years of war, descending through five dungeon floors to claim the legendary **Aether Core**. Fight monsters, gather materials, brew potions, and face bosses that test your brain as much as your blade.

The game is written in C for Windows. It has two ways to play, and both run on the same C rules:

| Mode | How it looks | How to start it |
|---|---|---|
| **Web UI** (default) | HTML/CSS/JS interface in your browser | `Dungeon.exe` |
| **Console** | Colored text menus | `Dungeon.exe --console` |

## How it works

`Dungeon.exe` contains all the game logic: combat, loot, XP, crafting, puzzles, timers and saves. When it starts, it runs a small local server on `127.0.0.1:8147` and opens `ui/index.html` in your browser. The page only displays the game and sends your clicks back to the C program.

## Features

- **Five dungeon floors**, each with three monster encounters followed by a boss
- **Puzzle bosses**: attacking means solving a problem before the timer runs out
- **Crafting system** with 12 recipes: healing, strength, stun, return, aroma and intelligence
- **Leveling**: gain XP, raise your max HP, restore health at the church
- **Monster Aroma**: make a floor tougher in exchange for bigger rewards
- **Save and resume** (`savegame.dat`, shared by both modes)

## The Bosses

| Floor | Boss | Puzzle | Time |
|---|---|---|---|
| 1 | Geometry Gate | Area of a rectangle | 10 s |
| 2 | Physics Archer | Distance, speed and time | 10 s |
| 3 | The Bridge of Pythagoras | Hypotenuse calculation | 10 s |
| 4 | The Heavy Boulder | Force, mass and acceleration (F = ma) | 10 s |
| 5 | M.A.D.Z | Type a random 10-character signature | 8 s |

A wrong answer or a timeout means the boss hits you. An Intelligence Potion reveals the answer to the next puzzle.

## Build and Run

Requires Windows and MinGW `gcc`.

```
cd Dungeon
gcc Dungeon.c -o Dungeon.exe -lm -lws2_32
Dungeon.exe
```

Your browser opens the game. Keep the console window open while you play, and press `Ctrl+C` in it to stop the game.

In combat, press `1` to strike, `2` to flee and `3` to open the satchel.

## Project Structure

```
Dungeon-game/
├─ Dungeon/
│  ├─ Dungeon.c        Game rules and console mode
│  └─ ui_server.inc    Local web server and API (included by Dungeon.c)
├─ ui/
│  └─ index.html       Browser interface
├─ .gitignore
└─ README.md
```

## Notes

- `ui/index.html` does not work on its own. Start `Dungeon.exe` first, because the page gets all its data from the C program.
- Windows only, because the game uses `conio.h`, `windows.h` and Winsock.
