This project is CyberNethackAndroid, a modernized Android port of NetHack 5.0.0, following a "thick native, thin wrapper" architectural model.

# Core Design Principles

When making architectural or UI decisions, adhere to these guiding principles:

- **Touch & Gamepad First**: The primary input methods are the touchscreen and physical gamepads. The soft keyboard should **never** be required for gameplay, only for text/numeric entry.
- **Native Android Experience**: Avoid "PC-to-Android" ports that rely on virtual cursors or keyboard emulation. The UI should feel native, using Android-appropriate gestures, haptics, and layout patterns (inspired by the philosophy of NetHackDS).
- **Full screen and immersive**: The original version of this port made these features optional, but this is a game. Fullscreen and immersive just makes sense.
- **Radical Configurability**: NetHack's complexity is extreme. The interface must be highly flexible and configurable to accommodate diverse playstyles rather than enforcing a single "correct" control scheme.
- **Modern Performance**: Target modern Android features (like 16KB page alignment) while maintaining the core stability of the NetHack 5.0.0 engine.

# Architectural Quick Reference

The port uses a **Clean Overlay** strategy. The core NetHack source tree stays as close to vanilla as possible: Android-specific logic is isolated in `sys/android/`, `win/android/` and `include/androidconf.h`, plus a few small `ANDROID`-guarded blocks in `src/` and `include/`.

- **Native Engine (C)**: Located in `src/` and `include/`. Compiled into `libnethack.so`.
- **JNI Bridge**: `win/android/winandroid.c` implements the NetHack `window_procs` interface (`android_procs`) to communicate with the Java layer.
- **Entry Point**: `sys/android/androidmain.c` contains `NetHackMain` and uses `setjmp`/`longjmp` for lifecycle management.
- **Java UI Layer**: Located in `sys/android/forkfront/` (a Git submodule). This library handles rendering, menus, and input.
- **Android App**: Located in `sys/android/app/`. This is the Gradle project that packages the engine and UI.

# Technical Standards & Style

- **C Coding Style**:
    - **Indentation**: 4 spaces, **no tabs**.
    - **ANSI Definitions**: Use ANSI function definitions, with the return type, declarator and opening brace each on their own line.
    - **Line Limit**: Max 78 characters.
    - See `DEVEL/code_style.txt` for exhaustive details.
- **Java Coding Style**:
    - Standard Android conventions, but **Java only**.
    - Maintain the legacy package structure in `sys/android/forkfront/lib/src`.

# Component Mapping

| Area | Native (C) | Bridge (Java) | UI Implementation (Java) |
| :--- | :--- | :--- | :--- |
| **Map/Tiles** | `src/display.c` | `NetHackIO.java` | `NHW_Map.java`, `Tileset.java` |
| **Messages** | `src/pline.c` | `NetHackIO.java` | `NHW_Message.java` |
| **Stats** | `src/botl.c` | `NetHackIO.java` | `NHW_Status.java` |
| **Menus** | `src/window.c` | `NetHackIO.java` | `NHW_Menu.java`, `NH_Dialog.java` |
| **Gamepad** | N/A | `NetHackIO.java` | `gamepad/GamepadDispatcher.java` |
| **Coordination**| `androidmain.c` | `NetHackIO.java` | `NH_State.java` (The "Brain") |

# Workflow: Build, Install, and Run

## Building
The build system is a hybrid of traditional Makefiles (for native code) and Gradle.
1. **Navigate to the Android directory**: `cd sys/android`
2. **Execute Build**: `./gradlew assembleDebug`
   - *Note*: A fresh checkout needs a one-time setup first (submodule, Makefiles, Lua, NDK path); see the [Build Guide](DEVEL/android-port-build.md). After that, this handles native compilation via NDK and data file compilation.
   - **Efficiency**: Avoid full rebuilds. Rely on incremental builds to save time.

## Installation
The resulting APK is located at:
`sys/android/app/build/outputs/apk/debug/app-debug.apk`

To install via CLI (assuming a device/emulator is connected):
```bash
adb install -r sys/android/app/build/outputs/apk/debug/app-debug.apk
```

## Running & Testing
To launch the application on a connected device:
```bash
adb shell am start -n com.hacktechdev.cybernethackandroid/com.tbd.forkfront.ForkFront
```

- **Emulators**: The native library is built for `arm64-v8a` only. An `x86_64` build requires changing `TARGET` in `sys/unix/hints/android.500` as well as `android.abi`.
- **Real Hardware**: The application can take significant time to initialize on the first run.
- **Manual Interaction**: When testing on real hardware, you must provide clear instructions for the human operator and wait for their feedback.

# Working with the Frontend (ForkFront)

Requests involving the **"frontend"**, **"UI"**, or **"user interface"** refer to the `forkfront` submodule located at `sys/android/forkfront/`.

- **Independent Management**: This is a standalone Git submodule. Changes to the UI must be committed within this submodule specifically.
- **Git Operations**: Always use the `-C` flag for git operations in this directory (e.g., `git -C sys/android/forkfront commit ...`).
- **Composite Build**: The main Android build automatically includes local changes from this submodule via Gradle.

# Critical Constraints & Guidelines

- **Language**: This is a **Java-only** project. **NEVER** introduce Kotlin or suggest a migration.
- **Submodules**: **ALWAYS** use `git -C` for any operation targeting `sys/android/forkfront/`.
- **UI Modifications**: 
  - To add engine-to-UI calls: Modify `winandroid.c` (C), `NetHackIO.java` (Java), `NH_Handler.java` (Interface), and `NhEngineCallbacks.java` (Implementation).
  - To change UI behavior: Focus on `sys/android/forkfront/` and `NH_State.java`.
- **Environment**: Requires JDK 17, Android SDK 34, and NDK `21.4.7075529`.

# Documentation Reference

For deeper dives, see:
- [Architecture](DEVEL/port-architecture.md): Structure, data flow and component layers.
- [Build Guide](DEVEL/android-port-build.md): Full prerequisites and troubleshooting.
