# JGL - Java Games Launcher (Nintendo 3DS)

[Français](README.md) | **English**

Runs Java phone games (J2ME / MIDP 2.0, `.jar` files) on the Nintendo 3DS.

**Open source project**, under the MIT license (see `LICENSE`): anyone can use, modify and share the code freely. Contributions are welcome.

**Status: about 85% functional.** Most 2D games start and are playable. 3D games (M3G), networking and some audio formats are not supported yet (see [Limitations](#limitations)).

No games are included: only use games you own.

<p align="center">
  <img src="docs/captures/01_accueil.png" width="400" alt="Home screen">
  <img src="docs/captures/02_jaquettes.png" width="400" alt="Cover library">
</p>

## Consoles

- **Old 3DS / 2DS**: the target console. JGL is optimized for it.
- **New 3DS / New 2DS XL**: also works, and faster thanks to the faster CPU, which JGL turns on by itself.
- **[Azahar](https://azahar-emu.org/) emulator**: development and testing were done with Azahar on PC, then on a real 3DS.

A console with custom firmware (Luma3DS) is required.

## Installation

1. Download `JGL.cia` from the [Releases](https://github.com/Lamine10x/JGL/releases/latest) page (or use `dist/JGL.cia`), copy it to the SD card and install it with FBI. For the Homebrew Launcher, copy `dist/JGL.3dsx` to `/3ds/` instead.
2. Copy your `.jar` games to `/jgl/games/` (start with `dist/demo.jar`).
3. Open JGL from the HOME menu.

For sound, the `/3ds/dspfirm.cdc` file is needed: Rosalina menu (L + Down + SELECT) > Miscellaneous options > Dump DSP firmware.

## Features

### Home screen
Welcome screen at startup, with a banner and jingle in the 3DS HOME menu. The home screen colors follow the chosen theme.

### Game library
- **Two views**: covers (showing a picture of your last session) or a compact list.
- **Game details**: publisher, version, resolution, display mode, size, last played, play time, rating and favorite.
- **Tabs**: All, Favorites, Recent and Settings.
- **Search** by name or publisher with the 3DS keyboard.
- **Sorting** by name, rating, play time or favorites first.
- **Touch**: everything also works with the stylus.

| Covers | List |
|---|---|
| ![Covers](docs/captures/02_jaquettes.png) | ![List](docs/captures/03_liste.png) |
| **Favorites** | **Recent** |
| ![Favorites](docs/captures/06_favoris.png) | ![Recent](docs/captures/07_recents.png) |

### Per-game settings
- **Options (L)**: phone screen size (detected automatically), display (fit smooth, fit sharp, full screen, rotated console, rotated image), speed, quality (half resolution for smoother big games), favorite and a 0 to 5 star rating.
- **Keys (Y)**: each A, B, X, Y, L, R button can become any phone key (0-9, *, #, soft menus, arrows, touch the screen). Diagonals 1 3 7 9 are also available. JGL suggests suitable keys for each game.

| Game options | Game keys |
|---|---|
| ![Options](docs/captures/04_options.png) | ![Keys](docs/captures/05_touches.png) |

### In game
- **Phone keypad** on the bottom screen: 0-9, * and #, left and right soft menus, OK.
- **Stylus mode** (SELECT) for touch games.
- **Frames-per-second counter** (START).
- **Game saves** (RecordStore) in `/jgl/saves/`.
- **Sound**: MIDI, WAV, MMAPI tones and Nokia ringtones.

| Loading | In game (included demo) |
|---|---|
| ![Loading](docs/captures/09_chargement.png) | ![In game](docs/captures/10_en_jeu.png) |

If a game crashes, JGL explains why and offers to retry with another screen size. Details are written to `/jgl/log.txt`.

![Error](docs/captures/11_erreur.png)

### 11 animated themes
Blue, Purple, Red, Orange, Green, Pink, Lollipop, Cyberpunk, Black, White and B&W. Each theme has its own animated background: bubbles, stars, embers, leaves, fireflies, hearts, lollipops, neon rain, snow, blocks…

![Themes](docs/captures/13_themes.png)

The home screen takes the theme colors too:

![Home screen by theme](docs/captures/14_accueil_themes.png)

### 3D effect
With the 3D slider, covers and the title pop out of the screen and the background moves back. 3D turns off on the home screen and during games.

| Left / right image | Anaglyph view (red-cyan glasses) |
|---|---|
| ![3D stereo](docs/captures/17_3d_stereo.png) | ![3D anaglyph](docs/captures/16_3d_anaglyphe.png) |

### Atmosphere
- Original background music in the menu: a gentle version for light themes, a more melancholic one for dark themes. It stops during games.
- Menu sounds.
- Smooth animations, which can be turned off.

### Languages
French and English. JGL uses the console language by default, and it can be changed in Settings.

| Settings (French) | English |
|---|---|
| ![Settings](docs/captures/08_reglages.png) | ![English](docs/captures/12_english.png) |

## Controls

| Launcher | | In game | |
|---|---|---|---|
| Left / Right | change game (covers) | D-pad / stick | directions |
| Up / Down | change tab (covers) | A | OK |
| L | game options | L / R | left / right soft menus |
| Y | game keys | B, X, Y | 0, *, # |
| X | search | SELECT | stylus mode |
| A | play | START | FPS counter |
| START | quit | START + SELECT | quit the game |

In-game keys can be changed for each game (Y button in the library).

## Limitations

- 3D games (M3G / Mascot Capsule): not supported yet.
- Networking: not supported.
- MP3 and AMR sounds: not supported.
- Very large games can be slow on Old 3DS. The Quality option (half resolution) helps.

## Building

`build.bat` (devkitPro + JDK 17 + Python). Also put `makerom.exe` (3DSGuy/Project_CTR project) and `bannertool.exe` (Steveice10/bannertool project) in `tools/`.
`host/build.bat` builds the PC test bench.

## Code

- `source/vm.c`, `interp.c`: Java virtual machine (classes, GC, threads, bytecode)
- `source/native.c`, `gfx.c`, `util.c`: native functions, drawing, ZIP/PNG
- `source/audio.c`, `image.c`: sound, JPEG (`stb_image.h`, public domain)
- `source/ui.c`, `ui_fond.h`, `music.h`, `main.c`: launcher, animated themes, music and 3DS platform
- `javalib/`: J2ME API in Java, compiled into `romfs/classes.jar`
- `test/`: demo game and self-tests

The games shown in the screenshots are made-up examples for this presentation.

## License

Code under the MIT license (`LICENSE`). Third-party components: `stb_image.h` (public domain / MIT), DejaVu Sans font (free license).
