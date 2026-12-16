# CyberNethackAndroid Port Architecture

How the CyberNethackAndroid Android port is put together on top of NetHack 5.0.0. For
build instructions, see [android-port-build.md](android-port-build.md).

## 1. Overview

The port follows a "thick native, thin wrapper" model. The NetHack engine is
compiled into a native shared library (`libnethack.so`), and a Java
application provides the UI. The two communicate over JNI, through NetHack's
standard `window_procs` interface.

It is a **clean overlay**: Android code is kept apart from the engine, and the
few changes the engine needs are small and guarded by `ANDROID` or
`ANDROID_GRAPHICS`.

## 2. Repository Structure

### CyberNethackAndroid (this repository)

| Path | Role |
| :--- | :--- |
| `src/`, `include/`, `dat/`, `util/` | NetHack 5.0.0 engine, data and build tools |
| `win/android/winandroid.c` | JNI bridge and window port (`android_procs`) |
| `sys/android/androidmain.c` | Engine entry point (`NetHackMain`), exit and startup logic |
| `sys/android/androidunix.c` | Unix-like system glue |
| `include/androidconf.h` | Engine configuration for Android |
| `sys/unix/hints/android.500` | Compiler, flags and link rule for `libnethack.so` |
| `sys/android/app/` | Gradle application module: manifest, resources, assets |

Engine files that contain Android-specific blocks:

- `include/global.h`: includes `androidconf.h`
- `include/winprocs.h`, `src/windows.c`: register the window port
- `src/cfgfiles.c`: configuration file lookup
- `src/files.c`: listing of saved and still-running games

### ForkFront (the UI library)

The UI lives in a separate repository, included as a Git submodule in
`sys/android/forkfront/`. Gradle includes it as a composite build
(`includeBuild`), so local changes there are picked up by the APK build.

Java sources are under `lib/src/com/tbd/forkfront/`.

## 3. Layers and Data Flow

### Native engine (C)

The game runs on a background thread. It knows nothing about Android; it only
calls functions in the `window_procs` struct named `android_procs`.

### JNI bridge (`winandroid.c`)

Each `and_*` function implements one `window_procs` operation by calling a
Java method. For example, `and_putstr` calls `putString` on the `NetHackIO`
instance.

`Java_com_tbd_forkfront_engine_NetHackIO_RunNetHack` looks up the Java methods
by name and signature. If a required one is missing, it logs the failure and
returns without starting the game.

### Engine interface (Java, package `engine`)

- `NetHackIO`: owns the engine thread (`nh_thread`) and receives the calls
  from the bridge. It posts UI work to the main thread, and queues player
  input for the engine thread.
- `NH_Handler`: interface defining the engine's callbacks.
- `NhEngineCallbacks`: implements `NH_Handler` on the main thread.
- `NetHackViewModel`: creates the engine and state objects and keeps them
  alive when the activity is recreated.

### UI (Java)

- `NH_State`: coordinates the UI components.
- `window/map/`: map rendering and input (`NHW_Map`, `Tileset`).
- `window/message/`: message log and status (`NHW_Message`, `NHW_Status`).
- `window/menu/`, `window/text/`, `dialog/`: menus, text windows and dialogs.
- `gamepad/`, `input/`: gamepad bindings, touch and key handling.
- `widgets/`: the configurable on-screen overlay.

## 4. Execution Lifecycle

1. The manifest starts the `com.tbd.forkfront.ForkFront` activity.
2. `NetHackViewModel` creates `NetHackIO` and `NH_State`.
3. `NH_State` calls `NetHackIO.start()` with the data directory.
4. The engine thread loads the native library and calls `RunNetHack`, which
   changes to the data directory and calls `NetHackMain`.
5. The engine runs its game loop, sending UI updates through the bridge.
6. When the game ends, `nethack_exit()` uses `longjmp` to return to
   `NetHackMain`, and from there to Java, which then ends the process.

## 5. Build System

Gradle's `buildNative` task (`sys/android/app/build.gradle`) runs before every
APK build:

1. Runs `sys/unix/setup.sh` with the `android.500` hints file if
   `src/Makefile` is missing.
2. Builds the host tools (`makedefs`, `dlb`, `tilemap`) with `gcc`.
3. Generates `src/tile.c` and packs the game data into `dat/nhdat`.
4. Removes host objects, then runs `make android-all` to compile Lua and the
   engine with the NDK.
5. Copies `libnethack.so` to `app/libs/<abi>/` and the data files to
   `app/assets/nethackdir/`.

Gradle then packages the APK and aligns it for 16KB pages.

## 6. Key Files for Modification

- **Adding an engine-to-UI callback**: `win/android/winandroid.c`, then
  `NetHackIO.java`, `NH_Handler.java` and `NhEngineCallbacks.java` in
  ForkFront.
- **Changing the UI**: the ForkFront submodule.
- **Changing engine features for Android**: `include/androidconf.h`.
- **Changing native build flags**: `sys/unix/hints/android.500`, then re-run
  `setup.sh`.
- **Adding a packed data file**: the `dlb` file list in
  `sys/android/app/build.gradle`.
