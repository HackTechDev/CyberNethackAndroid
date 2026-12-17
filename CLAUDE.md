# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Design principles, the UI component map and general constraints are in AGENTS.md, imported here:

@AGENTS.md

## First-time setup

From the repo root (a fresh checkout has none of this):

```bash
git submodule update --init sys/android/forkfront   # required, Gradle includes it as a composite build
sh sys/unix/setup.sh sys/unix/hints/android.500     # generates the (gitignored) Makefiles
make fetch-lua                                      # downloads Lua into lib/
```

Set `sdk.dir` and `ndk.dir` in `sys/android/local.properties` (or export `ANDROID_NDK_ROOT` for the NDK). The host also needs `gcc`, `make` and `curl`.

## Commands

Run from `sys/android/`:

```bash
./gradlew assembleDebug            # native + data + APK
./gradlew installDebug             # same, then install on the connected device
./gradlew clean                    # also runs `make clean` at the repo root
./gradlew lint
./gradlew connectedAndroidTest     # instrumented tests; needs a device or emulator
./gradlew connectedAndroidTest -Pandroid.testInstrumentationRunnerArguments.class=dev.hacktech.cybernethackandroid.SmokeTest#testLibraryLoading
```

`SmokeTest` (library loading and JNI linkage) is the only instrumented test. ForkFront has unit tests: run `./gradlew :lib:testDebugUnitTest` from `sys/android/forkfront/`. Other changes are verified by playing. The `test/*.lua` files are upstream engine tests, run inside the game in wizard mode with `#wizloadlua`, and need a build without DLB.

## Native build pipeline

`preBuild` depends on the `buildNative` task in `sys/android/app/build.gradle`, one shell chain that compiles in two passes sharing the same directories:

1. **Host pass** (`gcc`): builds `makedefs`, `dlb` and `tilemap`, generates `src/tile.c`, and packs game data into `dat/nhdat`.
2. **Target pass** (NDK clang): deletes the host objects and host Lua, then runs `make android-all` to build `src/libnethack.so`.

The `.so` is copied to `app/libs/<abi>/`, and the data to `app/assets/nethackdir/`; both are generated and gitignored.

- "File in wrong format" link errors mean host objects leaked into the target pass. Run `make clean` at the root.
- `setup.sh` only runs when `src/Makefile` is missing. After editing `sys/unix/hints/android.500`, re-run it by hand or the change has no effect.
- `android.abi` and `android.platform` in `local.properties` only choose the output directory. The compiler target is hardcoded in the hints file (`TARGET = aarch64-linux-android`, `API = 21`), so building for x86_64 means changing it there too.
- `TILES_IN_GLYPHMAP` must be defined in both passes, or the generated tile table won't match the engine.
- The data files packed into `nhdat` are listed explicitly in `build.gradle`, mirroring `DATDLB` in `sys/unix/Makefile.top`. New data files must be added there.

## Engine integration

- `RunNetHack` (in `win/android/winandroid.c`) looks up every Java callback by name and JNI signature, changes to the game directory, then calls `NetHackMain` in `androidmain.c`. If a required method is missing, it logs and returns without starting the game. Changing a callback signature therefore needs matching edits in the C file and in the submodule.
- `nethack_exit()` uses `longjmp` to return to `NetHackMain`, and from there to `NetHackIO`, which then ends the process with `System.exit(0)`.
- Java queues a save request when the app leaves the foreground; the engine thread handles it by calling `SaveNetHackState`, and only while it is waiting for input. `NetHackMain` also writes a `.meta` file beside the save (role, race, gender, alignment, wizard) for the Java UI to read.
- Exporting and importing games (`SaveTransfer.java` in ForkFront) copies only the files matching its `GAME_FILE` pattern: a new kind of save file must be added there. An import is applied at the next start, before the engine opens its files.
- The map editor (`mapeditor/` in ForkFront) writes a level as a Lua `des.*` script. `TryLevel.java` restarts the app and passes the script through `NETHACK_TRYLEVEL`; `try_level()` in `androidmain.c` loads it in a debug-mode game named `Maptest`. Any Lua error stops the loading, and is written to `paniclog`.
- `sys/android/app/assets/mapeditor/catalog.tsv` lists what the editor can place. Run `python3 sys/android/tools/make_map_catalog.py` after changing the tiles, `include/monsters.h` or `include/objects.h`. Without this file, the editor is hidden.
- The engine sets a umask that applies to the whole process: a folder created from Java once the game has started can't be entered unless you call `setExecutable(true, true)` on it.
- "Save and quit" sends abort commands; `and_nh_poskey()` saves and exits at the one received while the engine waits for a command. Never use it when Android may kill the process (`onCleared()`): a full save deletes the level files as it goes, so use `saveState()` there.
- Keep save file compression off (`COMPRESS` in `include/androidconf.h`): Android kills the external compressor, which destroyed saved games.
- `include/androidconf.h` is the place for engine feature switches on Android.
- The engine is not completely vanilla. Small `ANDROID` / `ANDROID_GRAPHICS` blocks exist in `src/files.c` (listing saved and still-running games), `src/cfgfiles.c` (config file lookup), `src/windows.c`, `include/winprocs.h` and `include/global.h`. Expect conflicts there when merging upstream, and keep new engine edits behind those guards.

## French translation and Cyberpunk theme

Imported from a separate PC project (`NetHack-5.0.0`, branch `cybernethack`), without its Qt, X11 and curses parts. `CYBERPUNK.md` describes the theme.

- `src/nhi18n.c` loads a message catalog chosen by `OPTIONS=language:<lang>`: `fr@cyber` (default, set by `NHI18N_DEFAULT_LANG` in `include/unixconf.h`), `fr` or `en`. Mark new text with `_()` and friends (`include/nhi18n.h`).
- `po/fr.po` is the French catalog. `po/themes/fr@cyber.po` holds only the entries the theme changes; the build merges the two.
- The core translates prompts before they reach the window port, so `winandroid.c` must never match English prompt text alone.
- Everything sent to Java is UTF-8 (`useCP437Decoder` is false). `winandroid.c` converts leftover CP437 bytes, including IBMgraphics map symbols. Use `create_jstring()`, not `NewStringUTF()`, which aborts on text truncated inside a character.
- `make android-i18n` builds the catalogs and translated data with the host `makedefs`. Translated data files go into `nhdat`; the `.mo` files are separate assets.
- Bump `sys/android/app/assets/ver` when data files change, or existing installs keep the old ones. Change only the last digit: a new tens digit replaces the player's `defaults.nh`, and a new hundreds digit deletes saves.
- Do not run `make update-po` here: the Qt, X11 and curses sources are missing, so their strings would be dropped.
- The Language setting (`GameLanguage.java` in ForkFront) passes `language:<lang>` to the engine through `NETHACKOPTIONS`, which overrides `defaults.nh`, and puts the interface in the same language. Without a choice, the engine follows `defaults.nh` and the interface follows the phone. It applies when the game starts.
- Text drawn by ForkFront is in its `res/values/strings.xml` and `res/values-fr/`. The Cyberpunk words are in `sys/android/app/res/values-fr-rXC/`: XC is a private region code standing for the theme (`fr@cyber`). `sys/android/app/res/values-fr/` holds the app's other French text. Its `tileNames` array must stay in the same order as `tileValues`.
- The neon look is the app's dark theme: `sys/android/app/res/values-night/colors.xml` overrides ForkFront's colors (`md_theme_*`, `nh_*`). Keep ForkFront's own defaults neutral, since the English branch uses them.

## Commits

From CONTRIBUTING.md:

- Use Conventional Commits with a scope, e.g. `fix(bridge): null-check JNI env before invoking putString callback`. Keep commits small (about 200 lines), each one building on its own.
- Do not put AI attribution in commit messages or PR descriptions (no "Generated by" or "Co-authored-by" lines).
- UI changes are committed in the `forkfront` submodule, followed by a commit here that bumps the submodule pointer.
