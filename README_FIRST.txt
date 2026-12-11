# ZeroNex — extracted phone project source

This archive separates the source-code blocks from the uploaded `zeronex_gle_std.c`
conversation export into the file paths named in those blocks.

## Important status
- This is an extracted source project, NOT a compiled APK.
- It has not been built or tested in this environment.
- The supplied source describes an early foundation: C++ scene/engine core,
  2D physics, OpenGL ES renderer, JNI bridge, Kotlin Android shell, and a
  WebView editor.
- It does NOT yet implement the complete planned ZeroNex scope (full 3D
  editor/physics, model/asset pipeline, animation, scripting system,
  integrated AI assistant, cloud sync, or a verified game APK exporter).
- Do not treat a successful Gradle build as proof that all planned engine
  features work.

## Phone build notes
The Android module uses Kotlin + CMake/NDK. Code on the Go is a current
phone-oriented Android IDE. Its NDK/C++ build support is provided through
an NDK plugin; check the current app/plugin instructions before importing.
The current source's CMake path and Android build configuration may need
adjustment to match the installed plugin and SDK.

## Source layout
- `engine/` — C++20 engine core and tests
- `android/` — Android application module and WebView editor

## Next engineering steps
1. Import this folder into Code on the Go.
2. Install/enable its NDK/C++ plugin as documented by the app.
3. Configure the Android NDK, CMake, and Gradle versions.
4. Run a debug build and capture the complete build log.
5. Fix compile/link/runtime errors one at a time.
6. Only after the base app works, implement and test the missing ZeroNex systems.


## Code on the Go NDK plugin layout
A second Android-native copy is included at:
`android/app/src/main/cpp/`
This is the layout expected by the cotg NDK plugin documentation. The
Android Gradle module now points its CMake configuration to that copy.
The original desktop-testable source remains under `engine/`.

This layout adjustment is structural only. It has NOT been compiled or
verified on a device. A successful native-library build and a successful
Gradle APK build are still required, followed by on-device testing.
