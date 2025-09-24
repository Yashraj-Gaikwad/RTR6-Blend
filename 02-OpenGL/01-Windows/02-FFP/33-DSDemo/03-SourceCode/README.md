# DS Demo — Chandoba Chandoba Bhagalas Ka (OpenGL FFP on Windows)

A Win32/OpenGL Fixed-Function Pipeline demo with multiple timed scenes inspired by the Marathi balgeet "Chandoba Chandoba Bhagalas Ka". The app runs as a native Windows executable and renders scenes using classic OpenGL (GL/GLU) with textures via stb_image and basic Win32 input.


## Overview
- __Entry point__: `OGL_main.cpp` defines `WinMain`, window creation, the render loop, input, and OpenGL context setup.
- __Scenes__: Modular scene code under `scenes/` with a shared layer in `scenes/common.*` for camera state, helpers (`drawCube()`, `drawMoon()`), texture loading, and scene sequencing.
- __Timing__: Scenes are sequenced by time using `ELLAPSED_TIME`, `selectedScene`, and `START_TIME_*` macros in `scenes/common.h`.
- __Resources__: `OGL.rc` embeds app icon and background music; textures are loaded from PNG/BMP assets.

For creative and storyboard context, see `DS Demo Documentation.txt`.


## Directory structure (key items)
- `OGL_main.cpp`, `OGL_main.h` — Win32 entry point, WndProc, input, GL init, main loop.
- `build.bat` — One-click build script using MSVC tools (`cl.exe`, `rc.exe`, `link.exe`).
- `OGL.rc` — Win32 resources (icon `moon.ico`, music `ID_MUSIC`).
- `scenes/`
  - `common.h`, `common.cpp` — shared enums, timers, camera state, helpers, texture loaders.
  - `opening/`, `end_credits/`, `scene_1/` … `scene_10/` — per-scene code and assets.
- `external/` — third-party single-header libs: `stb_image.h`, `stb_truetype.h`, and `helper_timer.h`.
- Assets (examples): `bed.png`, `floor.png`, `rug.png`, `skybox_*.png`, `arial.ttf`.
- `DS Demo Documentation.txt` — song notes and suggested scene flow.


## Build requirements
- Windows 10/11.
- Microsoft Visual C++ toolchain (Visual Studio or Build Tools) with Windows SDK.
- Use the "x64 Native Tools Command Prompt for VS" (ensures `cl.exe`, `rc.exe`, `link.exe` are in PATH).


## Build
From the project root (`ProjectTemplate`):

```bat
build.bat
```
What it does:
- Compiles: `OGL_main.cpp`, `scenes/common.cpp`, and all `*.cpp` in `scenes/opening`, `scenes/end_credits`, and `scenes/scene_1` … `scene_10`.
- Compiles resources: `OGL.rc`.
- Links against: `opengl32.lib`, `glu32.lib`, `gdi32.lib`, `user32.lib`, `kernel32.lib`, `winmm.lib`.
- Output: `OGL_main.exe` in the project root.

Note: New scene folders are not auto-discovered. If you add `scenes/scene_11/`, include it in `build.bat` alongside the others.


## Run
- Double-click `OGL_main.exe`, or run it from a console in the project root.
- Background music is played from an embedded resource (`ID_MUSIC`) via WinMM.


## Controls
- __F__ — Toggle fullscreen.
- __Esc__ — Quit.
- __Mouse move__ — Look around (updates `yaw`/`pitch`).
- __W / A / S / D__ — Move camera on XZ plane.
- __+ / =__ — Move camera up (Y+).
- __-__ — Move camera down (Y-).

Adjust mouse sensitivity via `mouseSensitivity` in `OGL_main.cpp`.


## Scenes and sequencing
- Scene enum and start times are defined in `scenes/common.h`:
  - `SCENE_OPENING`, `SCENE_ONE`, …, `SCENE_TEN`, `SCENE_END_CREDITS`
  - `#define START_TIME_...` macros control when each scene begins.
- Shared state (camera, `ELLAPSED_TIME`, etc.) and helpers live in `scenes/common.cpp`.
- Example helpers:
  - `drawMoon()` uses GLU sphere with emissive material for glow.
  - `drawCube()` draws a unit cube with normals/texcoords.


## Textures and fonts
- PNG loader: `loadGLPngTexture()` / `loadPNGTexture()` using `stb_image.h`.
- BMP-from-resource loader: `loadGLTexture()` for Win32 resources.
- Font data: `stb_truetype.h` and `arial.ttf` are available for text rendering if needed by scenes.


## Troubleshooting
- __'cl.exe' or 'rc.exe' not found__: Use the Visual Studio "x64 Native Tools Command Prompt" or install the MSVC toolchain + Windows SDK.
- __Link errors for OpenGL libs__: Ensure Windows SDK components are installed (`opengl32.lib`, `glu32.lib`).
- __Resource compile failure (`OGL.rc`)__: Verify the resource file and referenced assets exist.
- __Black/missing textures__: Check relative paths for PNGs, and that the loader is called with correct file names.


## Credits
- stb single-header libraries by Sean Barrett.
- Learning resources and guidance: Astromedicomp and mentors credited in `DS Demo Documentation.txt`.


## License
Internal/demo project; no explicit license specified.
