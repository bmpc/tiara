# Tiara

A small Tetris clone written in C and [raylib](https://www.raylib.com/).

> ***No clankers were harmed in the making of this game!***

![Tiara screenshot](assets/tiara_ss_1.png)

## Features

- Classic 10×20 playfield with next-piece preview
- Scoring based on lines cleared at once (40 / 100 / 300 / 1200 × level)
- A new level every 10 lines, with pieces falling faster each level
- Sound effects and background music
- On-screen Play / Pause / Exit buttons

## Requirements

- A C99 compiler (clang or gcc)
- raylib, e.g. `brew install raylib` on macOS, or your distro's package on Linux
- macOS or Linux

## Build & Run

```sh
make        # build ./tiara
make run    # build and run
make debug  # debug build
make clean  # remove build artifacts
```

Run the game from the project directory so it can find the `assets/` folder.

## Controls

| Key       | Action             |
|-----------|--------------------|
| ← / →     | Move left / right  |
| ↓         | Soft drop          |
| Space     | Rotate             |
| P         | Pause / resume     |
| N         | New game           |
| Esc       | Quit               |

## License

The source code is released under the [MIT License](LICENSE).

The sounds and music in `assets/` come from [Pixabay](https://pixabay.com/) and are **not**
covered by the MIT License. They are used under the
[Pixabay Content License](https://pixabay.com/service/license-summary/). See
[assets/CREDITS.md](assets/CREDITS.md) for the authors.
