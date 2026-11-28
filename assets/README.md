# Assets

Everything here is loaded at runtime, so you can add or change content without touching code.

## questions/

One file per subject: `music.txt`, `math.txt`, `science.txt`, `reading.txt`.

```
Q: How many legs does a spider have?
A: 6
A*: 8
A: 10
A: 12
FACT: Spiders aren't insects! Insects have 6 legs; spiders are arachnids.
```

- `Q:` starts a question, followed by 2–4 answers. Mark exactly one correct answer with `A*:`.
- `FACT:` is the Fun Fact shown after answering (it can continue onto the next lines).
- Leave a blank line between questions. Lines starting with `#` are comments.
- Aim for about age 7 (grades 1–2): short words, short sentences. Run `./build.ps1 -Test` to check the files for mistakes.

Each Class asks 8 Questions and avoids repeats until every question in that subject has been
seen. Math also generates its own problems, and Music adds listening questions, so those two
files can stay short.

## sprites/ (optional art overrides)

All art is drawn in code by default. Drop a PNG here with one of these names and the game
uses it instead:

| File | Replaces |
|---|---|
| `title_background.png` | Title screen backdrop (1280×720) |
| `classroom.png` | Classroom walls, floor, and window (1280×720) |
| `playground.png` | Recess playground backdrop (1280×720) |
| `cafeteria.png` | Cafeteria room backdrop (1280×720) |

Characters, desks, and props are still drawn on top.

## fonts/

- Sniglet ExtraBold (headings) and Atkinson Hyperlegible (body text), both under the SIL Open
  Font License (see the `OFL-*.txt` files).

## sounds/

Reserved for recorded sounds. Today every sound and song is generated in code
(`src/engine/Audio.cpp`).
