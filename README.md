# Room Reconstruction

A real-time 3D reconstruction of a furnished room, written in C++17 with the classic fixed-function OpenGL pipeline and GLFW. You walk through the scene with a first-person camera.

The 5 × 5 m room has brick walls, a wooden floor and two double-casement windows with a landscape outside. It is furnished with a desk and a 15.6" laptop with a full QWERTY keyboard, a chest of drawers with a bulb lamp, a wardrobe, a floor lamp, a potted plant and a round carpet. Some objects are animated: the wardrobe doors open and close, the laptop lid folds down and back up, and the outer window sashes swing open after the handle turns.

Rendering details:

- All geometry is built from `GL_TRIANGLES` only. Surfaces are split into a fine grid (5 cm step, about 195k triangles), so the per-vertex Gouraud lighting falls off smoothly across walls and furniture.
- Static geometry is compiled once into display lists, so the dense mesh does not slow down drawing.
- Three light sources: the bulb lamp, the floor lamp and cool daylight from the windows (spotlight).
- The outdoor scene is drawn only inside the window openings, using the stencil buffer.
- Textures have mipmaps and anisotropic filtering. Anti-aliasing uses 4× MSAA, with a fallback for GPUs that do not support it.

## How to run

### Requirements

- CMake 3.16 or newer
- A C++17 compiler (MSVC on Windows, GCC or Clang on Linux)
- A GPU and driver with OpenGL 2.1 support

### Windows (Visual Studio)

GLFW is included as a prebuilt static library (`lib/glfw3.lib`, x64), so nothing else needs to be installed.

1. Open Visual Studio with the *Desktop development with C++* workload.
2. Choose **File → Open → Folder** and select the project folder. Visual Studio configures CMake automatically.
3. Select `RoomReconstruction.exe` as the startup item and run it.

Or from the command line:

```bash
cmake -S . -B build
cmake --build build --config Release
build\Release\RoomReconstruction.exe
```

Build for x64, because the bundled `glfw3.lib` is a 64-bit library.

### Linux

Install GLFW and the OpenGL development files first (example for Debian/Ubuntu):

```bash
sudo apt install build-essential cmake libglfw3-dev libgl-dev
```

Then build and run:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/RoomReconstruction
```

macOS is not supported, because the code includes `<GL/gl.h>`.

### Assets

Textures (`resources/textures/`) and the help image (`src/core/gui_help.png`) are looked up in the working directory, in the executable's directory and in up to four parent folders. You can start the program from the project root or straight from the build folder (`build/`, `build/Release/`, `out/build/x64-Debug/`).

### Controls

The program starts in full screen on the primary monitor, with the help panel visible.

| Key / action | Function |
|---|---|
| `W` `A` `S` `D` | Move horizontally |
| Mouse | Look around |
| `Space` / `Left Shift` | Move up / down |
| `Esc` | Leave view mode (release the cursor) |
| Left mouse click | Return to view mode |
| `Shift` + `Esc` | Close the program |
| `↑` + `↓` (together) | Show / hide the help panel |
| `F11` | Toggle full screen / windowed |

## Tech stack

- **C++17**
- **OpenGL 2.1** (fixed-function pipeline): immediate mode, display lists, built-in lighting and materials, stencil buffer, MSAA
- **GLFW 3**: window, OpenGL context, keyboard and mouse input
- **stb** (single-header libraries):
  - `stb_image`: loading JPG/PNG textures
  - `stb_image_resize2`: downscaling very large textures to at most 2048 px
  - `stb_easy_font`: key labels on the laptop keyboard, converted to triangles
- **GLM**: bundled in `vendor/` and on the include path, but not used by the current code
- **CMake**: build system

## Structure

```
room_reconstruction/
├── CMakeLists.txt            # Build configuration
├── ZMIANY.md                 # Changelog (in Polish)
├── lib/
│   └── glfw3.lib             # Prebuilt GLFW static library (Windows x64)
├── resources/
│   └── textures/             # floor, wall (brick), countertop, wood, steel
├── src/
│   ├── main.cpp              # Window and context setup, projection, main loop
│   ├── core/
│   │   ├── Assets.*          # Asset path lookup, texture loading (mipmaps, anisotropy)
│   │   ├── Camera.*          # First-person camera
│   │   ├── Geometry.*        # Triangle-only primitives (box, cylinder, sphere, lathe,
│   │   │                     #   tube, parametric surface...), materials, display-list cache
│   │   ├── GLCompat.h        # Shared OpenGL header and constants missing on Windows
│   │   ├── InputManager.*    # Keyboard and mouse handling, full-screen toggle
│   │   ├── UIManager.*       # Help panel overlay
│   │   ├── gui_help.png      # Help panel image
│   │   └── stb_impl.cpp      # The single stb implementation unit
│   └── objects/
│       ├── Objects.h         # Room layout constants and object render functions
│       ├── Room.*            # Walls and floor, lighting, animations, render order
│       ├── desk.cpp          # Desk
│       ├── laptop.cpp        # Laptop with an animated lid
│       ├── komoda.cpp        # Chest of drawers
│       ├── wardrobe.cpp      # Wardrobe with animated doors
│       ├── window.cpp        # Windows, glass, outdoor landscape
│       ├── floorlamp.cpp     # Floor lamp
│       ├── bulb.cpp          # Bulb lamp on the chest of drawers
│       ├── pot.cpp           # Flower pot
│       ├── Plant.cpp         # Plant (Bézier stems, curved leaves)
│       └── carpet.cpp        # Round carpet
└── vendor/                   # Third-party libraries: GLFW, GLM, stb
```

The room dimensions, window positions and light positions are set in the `layout` namespace in `src/objects/Objects.h`. The mesh density (`geo::gridStep`) is set in `src/core/Geometry.cpp`.
