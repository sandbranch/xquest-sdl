# Changelog

All notable changes to this project will be documented here.
Format follows [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

Four things the original does that the port did not, all read from
xquest.pas in the original distribution (the `archive-original-distribution`
release). They change the game, so demos recorded before them play out
differently now.

### Added
- Extra ships. The level table's `newman` was never read; now, as in
  `AddToScore` and `BonusShip`, every score passes through `add_score`,
  which gives a ship (with the woohoo) each time the score reaches the
  next threshold: the last extra ship's score plus the level's `newman`.
- The par time. Each level's `time` was never read; now the level clock
  (`TimeOnLevel`) runs through every tick of the level, lost lives
  included, and:
  - the countdown to par is drawn at the top right of the arena in the
    small digit font (`ShowCountDown`), which the port had loaded but
    never used;
  - finishing the level shows the original's bonus window (`GiveBonus`):
    LEVEL n COMPLETED, the time taken, par, and 500 points for each whole
    second under par, counted up and then poured into the score, with
    the phew and countdown sounds; a key or button hurries it along;
  - past par the game speeds up by one base speed for every 32 seconds
    over, as the end of the original's game loop does.
- `level_bonus`, `level_advance`, `life_restart` and `game_clock_tick`
  in game.c, so the game loop and the replay test share one copy of the
  level-end and lost-life logic.

### Added
- The game goes round again after level 50, as the original does
  (`LevelOver`, `ShowGameClockedMessage`); before, it simply ended.
  Each round gives the next rank in a window (XQUEST WARRIOR, WARRIOR
  SUPREME, COMMANDER, WARLORD, GOD) and starts again at level 1 with:
  - the speed raised by 0.2, 0.5, 1, 1.5 and then 2 base speeds
    (`GameClockedSpeedUp`), lost lives and par overruns included;
  - the attractor (`DoAttractor`): its sprite, loaded but unused until
    now, placed on each level away from the ship's start, pulling the
    ship towards it after the speed limit, with objects kept clear of it;
  - level 50's extra-ship step for every level past the first 50.
  The total level (`TotalLevel`) goes on counting: the level-end window
  and the high-score table show 51, 52 and so on. The original also
  draws the attractor's place on the first 50 levels, where it is
  unused; the port draws it only once the game has gone round, so
  recorded demos play as before. `level_advance` returns true on a new
  round. `test_rules` pins the round, ranks, speeds and the pull.

### Fixed
- Three compiler warnings (GCC 15, Debian build flags): the high-score
  name copies use snprintf instead of strncpy plus a manual terminator,
  and the countdown text buffer has room for any value. No change in
  behaviour.
- The gate, as `CheckWallCollisions` has it. The posts (the gate sprites)
  push the ship below them and destroy it on every difficulty, and so
  does the shut gate's bar at row 8; only a shield turns the ship back.
  The port treated the shut gate as plain top wall, so Wimp and Timid
  bounced off it, and had no posts at all. The ship counts as in the
  opening only between the posts' outer edges, and the open gate lets it
  out once it is above row 5. `test_rules` pins all of it.
- Where crystals, mines and bombs are placed (`NoOverlap`). They now keep
  clear of the enemy inlets halfway down each side wall and, on levels
  where the gate stands still, of the 18 rows under it, and spread over
  the original's whole range (`random(MineXMax-MineXMin)+MineXMin`); the
  port stopped 10 pixels short on the right and at the bottom.
- Timid now bounces off the walls, as Wimp does. The original destroys
  the ship on a wall only when `DiffLevel>1` (`CheckWallCollisions`);
  the port bounced on Wimp alone. `test_rules` pins it.
- Power-ups run on into the next level. The original clears them only
  when a life is lost (`NewLife`); the port cleared them at every level.
- Difficulty speeds. `main.c` had `{45, 54, 64, 77, 96}`; the original
  sets `round(64 * speedfactor)`, which is 45, 64, 64, 96 and 128. The
  speed now comes from `g_diff_levels` in `game_base_speed`.
- A lost life dealt the level afresh: new crystals and mines, and the
  count back to full. The original's `NewLife` only restarts it
  (`StartNewLevel`): the ship back at the start; enemies, shots, enemy
  mines and power-ups gone; the speed back to base; the crystals already
  collected stay collected, and the gate and the clock carry on.

### Changed
- `test_replay` re-pinned: `reference.dmo` was recorded before these
  changes, so once level 1 runs past par its flight meets a faster game.
  It now replays to 11,220 frames, 6 levels, 124 crystals, 39,400 points
  and 5 deaths, ending in game over. AQuest, the Asciiverse terminal port
  of this code, replays it to the same numbers. Re-pinned again for the
  gate: it leaves level 1 four frames sooner, level 2 is dealt from a
  different point in the random sequence, and the run ends in game over
  at 2,126 frames, 1 level, 16 crystals, 3,200 points, 3 deaths. And
  for the placement: level 1 is dealt differently, and the run ends in
  game over at 1,674 frames, 0 levels, 5 crystals, 1,200 points, 3
  deaths.

### Removed
- The `debian/` directory. It held a debhelper source-package tree
  (`control`, `rules`, `*.install`, `source/format`, `copyright`,
  `changelog`) that no build ever used: the `.deb` is built by
  `scripts/build-deb.sh`, which writes its own control file. Two
  packaging routes, one of them dead, is how the version numbering
  drifted apart in the first place.

### Changed
- The desktop entry and the man page, the only files in `debian/` that
  anything actually read, moved to `packaging/`. The man page is now a
  template whose version comes from `project(xquest VERSION ...)`.
- The `.deb` now carries `/usr/share/doc/xquest/copyright`, taken from
  `LICENSE`. That was the one thing the deleted DEP-5 file was for.
- CI builds and checks the `.deb` on every push, instead of the
  packaging path only ever running at release time.

## [1.1.1] - 2026-09-20

### Changed
- One release number for everything. `project(xquest VERSION ...)` in
  `CMakeLists.txt` is the single source: the binary (new `--version`),
  the `.deb`, the `.dmg`, the AppImage and the Windows installer all
  read it through `scripts/version.sh`, and a release build fails if the
  tag disagrees with it rather than shipping two different numbers.
- `debian/changelog` renumbered from `1.3-N` to the port's own releases.
  The `1.3` came from the 1994 game this ports, but no package was ever
  published under those numbers: the `.deb` has always taken its version
  from the release tag.
- Artifacts no longer mix `v1.1.0` and `1.1.0`: the tag's leading `v` is
  stripped everywhere, and the AppImage carries the version in its
  filename like the rest.
- `actions/checkout` bumped from v4 to v5 in both workflows, clearing
  GitHub's Node 20 deprecation warning. It is the only third-party
  action either workflow uses; every build step is plain shell.

### Added
- `--version`.

## [1.1.0] - 2026-09-20

The window finally behaves itself on a modern screen: it sizes to your
display, goes fullscreen, and remembers where you left it.

### Added
- `--scale N|auto` and `XQUEST_SCALE` to set the window size as a
  multiple of the 320x240 logical resolution. A requested scale is
  capped at what fits the display.
- `--fullscreen` and `XQUEST_FULLSCREEN`, plus an F11 / Alt+Enter
  toggle that works in the menu and in game. It is borderless desktop
  fullscreen, so no video mode switch, and the 4:3 picture is
  letterboxed.
- Ctrl+plus / Ctrl+minus resize the window one step at a time, matching
  the binding in mario-final-sdl.
- Window size and fullscreen state are remembered between runs, in a new
  `xquest.win` beside `xquest.cfg` in the config dir. It is deliberately
  a separate file: `xquest.cfg` stays byte-compatible with the 1994
  original. A run that was auto-fitted and never resized stays auto.
- `--windowed`, to undo a remembered fullscreen, and `--scale auto` to
  go back to fitting the display.
- A line on stderr at startup saying which scale was picked and why,
  as mario-final-sdl does.
- `test_display` covers the display hotkeys and the `xquest.win`
  round-trip against SDL's dummy video driver, so it runs headless in CI.

### Changed
- The window now sizes itself to the display instead of always opening
  at a fixed 960x720, which was tiny on a high-resolution screen. It
  picks the largest whole multiple of 320x240 that fills about 90% of
  the display's usable area, the same rule mario-final-sdl uses.

## [1.0.0] - 2026-08-29

Feature-complete against XQuest v1.3. Every subsystem of the original is
now ported: gameplay, audio, high scores, settings, and demo recording,
playback and attract mode. Settings and scores persist, and a test suite
guards the physics.

### Added
- Test suite (`ctest --test-dir build`), run in CI on Linux, macOS and
  Windows: config round-trip against the original's exact bytes, demo
  format and replay determinism, and an end-to-end replay of a recorded
  demo through the real engine that pins physics and the RNG stream.
- Demo recording and playback, in the original `xquest.dmo` format:
  `--record [FILE]` captures a game, `--play [FILE]` replays one. A
  load/save cycle reproduces the shipped 1994 `xquest.dmo` byte for byte.
- Play Demo and Record Demo entries in the main menu, so demos can be
  made and watched without the command line, as in the original's
  `DemoMenu`. Play Demo reads "(none yet)" until a demo exists.
- Attract mode: the menu plays a demo after 30 seconds idle, matching
  `MenuTimeOut` in the original. Enabled only when a demo file exists at
  `xquest.dmo` in the config dir, so a fresh install simply waits.
- `--dump-frames FILE` writes the renderer's own 320x240 buffer as raw
  BGRA while replaying a demo, running flat out rather than in real time,
  for piping into ffmpeg. Captures are pixel-exact and never touch
  anything else on screen.
- Gameplay video on the homepage, captured that way from a recorded demo.
- Demos replay deterministically: the recorded seed and difficulty are
  restored, and each frame stores the ship velocity after braking but
  before the speed clamp, exactly where the original captured it.
- Settings now persist between runs, in the original `xquest.cfg` format.
  Difficulty chosen in the menu is restored on next launch instead of
  resetting to Average every time.
- Settings and high scores now live together in `~/.config/xquest/`
  (honouring `$XDG_CONFIG_HOME`); on Windows and macOS they go to the
  native per-app directory. They stay two files in their original formats,
  `xquest.cfg` and `xquest.scr`. An existing writable copy beside the game
  data is used in place instead, preserving portable and original
  DOS-style installs. `$XQUEST_CONFIG_DIR` overrides both.
- Fields the port has no UI for (input sensitivity, key bindings, joystick
  calibration, Sound Blaster port/IRQ/DMA) are parsed and written back
  unchanged, so round-tripping an original file loses nothing. A load/save
  cycle reproduces both the shipped `distrib/xquest.cfg` and a
  player-modified file byte-for-byte.

### Fixed
- Wall collision was a plain bounding-box test, so the ship died whenever
  its box touched a wall. The original gates every wall test behind a
  pixel-accurate mask check (WallCollideHor/WallCollideVer), and the ship
  is a pointed sprite whose box juts past its pixels, so the port was
  killing players on grazes the original forgave.
- Closing the window during a game returned to the menu instead of
  quitting, because the game loop did not record why it stopped.
- High scores were written next to the game data, which is read-only on a
  packaged install, so `hi_save` failed silently and nothing persisted for
  anyone using the .deb, the AppImage or the Windows installer. They now
  go to the per-user directory, seeded on first run from the bundled table
  so the shipped scores survive.
- `CLAUDE.md` described `xquest.cfg` as a binary format. It is plain text
  with CRLF line endings and a `value label` per line.

## [0.8.0] - 2026-08-24

First playable release: a faithful, complete port of XQuest v1.3 to
Linux/SDL2.

### Added
- All 18 enemy types with original AI, collision, and scoring behaviour
- 8-channel PCM audio mixer (`xquest.snd`, 11025 Hz mono)
- High-score table, reading/writing the original `xquest.scr` binary format
- 3-D perspective starfield background and animated title screen
- Full keyboard, mouse, and joystick input
- Menu mouse support: hover to highlight, click to activate, scroll wheel
  to cycle items
- Wall-contact destruction on Timid+ difficulty, matching the original
- Homepage and README gameplay screenshots of the running SDL2 port

#### Step 1 - Build system + SDL2 skeleton
- `CMakeLists.txt` - CMake 3.16+ build, C99, SDL2, `XQUEST_ASSET_DIR` cache variable
  (defaults to `../xquest`), `-Wall -Wextra -Wpedantic`
- `src/assets.h` / `src/assets.c` - loads xquest.gfx binary (uint16-le width/height
  + palette-index pixels), expands VGA 6-bit palette (0-63) to 8-bit RGB
- `src/render.h` / `src/render.c` - 320×240 ARGB streaming texture; `render_sprite`
  treats index 0 as transparent; `SDL_RenderSetLogicalSize` for integer-scaled window
- `src/main.c` - 960×720 resizable window (3× logical), 15 ms fixed tick, cycles the
  24 ship rotation frames on screen; Escape to quit

#### Project scaffolding
- `CLAUDE.md` - full port architecture reference: system mapping table (Mode X →
  SDL2), object limits, collision approach, all 18 enemy types, sprite layout,
  suggested source tree, implementation notes
- `README.md` - project overview, build requirements, asset instructions, original
  author credit
- `LICENSE` - non-commercial attribution licence inheriting the spirit of Mark
  Mackey's original XQuest shareware terms

#### Asset pipeline (`tools/decode_assets.py`)
Decoder script that reads every original binary/text asset from `../xquest/` and
writes human-readable JSON to `assets/`. Run with `python3 tools/decode_assets.py`.

Decoded assets (14 JSON files):

| File | Source | Contents |
|------|--------|----------|
| `gamedata.json` | Pascal source | Game palette (255 entries, VGA 6-bit), title screen palette, title logo palette (32-entry red ramp, indices 224-255), 19 enemy kind definitions, 6 missile kind definitions, 50 level records, per-level enemy probability tables, 5 difficulty tiers, 7 power-up durations, 25 sound names, 5 completion rank names, smart-bomb flash palette, font ASCII map, starfield parameters, music note |
| `sprites.json` | `xquest.gfx` | 24 ship rotation frames, player missile, 3 collectible sprites (crystal/mine/smart-bomb), enemy mine, 87 enemy animation frames across 19 enemy kinds, 6 enemy missile sprites, HUD icons (ship/smart-bomb/crystal/7 power-ups), gate pair, 4 border corners, 12 enemy-gate frames, attractor sprite, 10 small-font digit glyphs; all as `{width, height, pixels[]}` palette-index arrays |
| `font.json` | `xquest.fnt` | 40 in-game display font glyphs (fixed bitmap) |
| `font2.json` | `xquest2.fnt` | Full Comix display font, variable-width glyphs keyed by ASCII code |
| `sounds.json` | `xquest.snd` | 25 named PCM sound effects (8-bit, 11025 Hz, mono) with durations and base64-encoded sample data |
| `hiscores.json` | `xquest.scr` | Player's current high-score table: 5 difficulty tiers × 10 entries |
| `hiscores_defaults.json` | `distrib/xquest.scr` | Factory-shipped high-score table (all zeroes) |
| `config.json` | `xquest.cfg` | Player's saved configuration: sensitivity, difficulty, input device, key bindings, joystick calibration, sound card settings |
| `config_defaults.json` | `distrib/xquest.cfg` | Factory-shipped defaults: volume 24, difficulty Average, default PC key bindings |
| `demo.json` | `xquest.dmo` | 14 493-frame (216 s) one-player demo recording: random seed + per-frame (delx, dely, buttons) |
| `title_screen.json` | `title.pbm` | 320×240 menu background; reconstructed from two double-buffered 320×120 XLib PBM pages, converted from Mode X planar to linear palette-index layout |
| `startpic.json` | `startpic.pbm` | 320×40 menu strip image, planar→linear converted |
| `title_logo.json` | `title0.gfx` | 160×45 XQUEST title logo in raw pixel format |
| `title_logo_pbm.json` | `title0.pbm` | 160×45 title logo in XLib PBM planar format, converted to linear |

#### Key findings documented during asset extraction
- **No music.** AdLib FM synthesis code (16 instrument definitions) was written
  but commented out before v1.3 shipped. The 25 PCM effects are the complete
  audio content.
- **XLib PBM format** reverse-engineered: 1-byte `bmwidth` + 1-byte `height`
  header, followed by `bmwidth × 4 × height` bytes of Mode X planar pixel data
  (4 planes per row, `bmwidth` bytes per plane). Images wider than 255 pixels
  (i.e. 320-wide) are stored as two concatenated half-height pages.
- **`distrib/`** contains the factory-default `xquest.cfg` and `xquest.scr`
  shipped with the game, distinct from the player-modified files at the repo root.
