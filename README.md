# SchoolOrFun

A cozy, Stardew-style 2D game about one kid's school day, for young players. Questions are aimed at about age 7 (grades 1–2).
Design notes are in [SchoolOrFun.md](SchoolOrFun.md), the game's vocabulary is in
[GLOSSARY.md](GLOSSARY.md), and key decisions are in [docs/adr](docs/adr).

## A School Day

Character Creator → **Music** → Hallway Run → **Math** → Hallway Run → **Recess** →
**Science** → Hallway Run → **Lunch** → **Reading** → Report Card

- **Classes**: 8 Questions each, with a Fun Fact after every answer. Click Distractions away
  to protect your Focus, but ignore the **Bait** ("Click me!" notes, funny doodles).
  Low Focus makes the question wobble and the timer run faster.
- **Hallway Runs**: a side-scroller. Walk right to the next door before the bell, jumping
  over buckets, books, backpacks and rolling balls, and watch for kids crossing the hall.
  Shift sprints, but the Hall Monitor sends you back if they see you running. Gold stars add 2 seconds.
  Running out of time makes you **Tardy** (−1 star in the next class).
- **Recess**: walk up to Dodgeball, Tag, or Hide and Seek.
- **Lunch**: build a Tray (one from each food group = a Balanced Tray, which helps Focus in
  Reading), then sit with a Classmate and Chat.
- **Stars** (0–3 per Class, Hallway Run, and Recess game) go into the **Star Bank**, which
  unlocks Locked Items in the Character Creator. Friendships (0–5 hearts) carry over
  between days, and close friends help you out.

The game auto-saves at the end of each day to `%APPDATA%\QuinnGames\SchoolOrFun\save.txt`.

## Controls

| | |
|---|---|
| Mouse | Menus, answers, Distractions, Character Creator, Lunch |
| WASD / Arrows | Walk |
| Space or W | Jump (Hallway Run) |
| Shift | Sprint |
| Space (or E) | Interact: join a game, peek, sit down |
| Mouse aim + click | Throw (Dodgeball) |
| Enter | Next (after a Fun Fact) |
| Esc | Pause |

The speaker button in the top-right corner toggles sound.

## Building (Windows)

Needs: LLVM-MinGW (clang), CMake ≥ 3.24, Ninja. SDL3 is downloaded automatically the first
time you configure.

```powershell
./build.ps1          # build
./build.ps1 -Run     # build and play
./build.ps1 -Test    # build and run the rules tests
```

`build.ps1` uses CMake/Ninja from your PATH, or portable copies in `.tools/` if they're
missing. The game is `build/SchoolOrFun.exe`, and it needs the `assets/` folder next to it
(the build copies it there).

## Project layout

```
src/engine/   Renderer (OpenGL behind a small interface), fonts, synth audio, input
src/game/     Rules (Day, Questions, Cast, Appearance) and one file per scene
assets/       Questions, fonts, and optional art overrides (see assets/README.md)
tests/        Rules tests (no window needed)
```

## Debug / screenshot options

```
SchoolOrFun.exe --step 3                     # start at schedule step 3 (Math)
SchoolOrFun.exe --game dodgeball             # jump into a Playground Game (dodgeball|tag|hide)
SchoolOrFun.exe --step 1 --shot 120:shot.bmp # save a screenshot on frame 120, then quit
SchoolOrFun.exe --step 0 --monkey 20000      # random-input stress test
```

Scripted runs are muted, run at a fixed time step, and never touch the real save file.

## Porting to iPad (later)

SDL3 already supports iOS and touch. The plan: add a Metal (or SDL_GPU) backend behind
`Renderer`, and map an on-screen joystick and buttons to the existing input `Action`s.
A new backend needs three things beyond plain triangles: repeating textures (the surface
`Pattern`s), and an offscreen layer plus an outline shader (`beginOutline`/`endOutline`,
which give characters and props their dark edge).
See [ADR 0001](docs/adr/0001-sdl3-opengl-behind-renderer.md).
