# Articulus – Software Engineer (C++) Assignment

A clean, modular, zero-third-party-library C++11 solution implementing:

1. **Problem 1 – Circle Rasterization** (`Problem1_CircleRasterization`)
2. **Problem 2 – Best-Fit Circle** (`Problem2_BestFitCircle`)
3. **Extra Credit – Best-Fit Ellipse** (`ExtraCredit_BestFitEllipse`)

Built directly on top of the supplied OpenGL/GLUT `Canvas` skeleton with Visual Studio 2013 (`v120`, Win32) project files (forward-compatible with Visual Studio 2017/2019/2022) and a cross-platform `CMakeLists.txt`.

---

## Project Architecture

```text
Articulus_Cpp_Assignment/
├── ArticulusAssignment.sln          # Master Visual Studio solution (all 3 apps)
├── CMakeLists.txt                   # Cross-platform build (Windows/Linux/macOS + unit tests)
├── README.md
├── Common/                          # Shared foundation (GUI + pure math)
│   ├── Canvas.h / Canvas.cpp        # Extended GLUT canvas (adds glutMotionFunc, drawCircleF, drawEllipseF)
│   ├── CoordinateMapper.h / .cpp    # Logical 20x20 grid <-> canvas pixel space mapping
│   ├── GeometryUtils.h / .cpp       # Point2D, Circle2D, Ellipse2D, 3x3 linear solvers
│   ├── GridModel.h / .cpp           # 20x20 grid state & O(1) nearest-point hit-testing
│   └── glut.h / glut32.lib / glut32.dll
├── Problem1_CircleRasterization/    # Mandatory Problem 1
│   ├── Problem1_CircleRasterization.vcxproj (.filters)
│   ├── main.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── CircleRasterizer.h / .cpp    # O(r) scanline annular nearest-neighbor rasterizer
├── Problem2_BestFitCircle/          # Mandatory Problem 2
│   ├── Problem2_BestFitCircle.vcxproj (.filters)
│   ├── main.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── CircleFitter.h / .cpp        # Centroid-shifted Kasa + Levenberg-Marquardt geometric fit
├── ExtraCredit_BestFitEllipse/      # Optional Extra Credit
│   ├── ExtraCredit_BestFitEllipse.vcxproj (.filters)
│   ├── main.cpp
│   ├── MyCanvas.h / MyCanvas.cpp
│   └── EllipseFitter.h / .cpp       # Halir & Flusser (1998) direct least-squares ellipse fit
├── Tests/
│   └── unit_tests.cpp               # Standalone C++ unit tests (no OpenGL required)
└── Documentation/
    ├── Algorithm_Explanation.md
    ├── Testing_Report.md
    └── Screenshots/
        ├── Initial_Grid.png
        ├── Circle_Rasterization.png
        ├── Selected_Points.png
        ├── Best_Fit_Circle.png
        └── Best_Fit_Ellipse.png
```

---

## Build & Run Instructions

### Option A: Visual Studio (Windows, Recommended)

1. Open `ArticulusAssignment.sln` in Visual Studio 2013 (or a newer Visual Studio — accept the platform toolset retarget prompt if prompted).
2. Select configuration **Debug | Win32** or **Release | Win32** (must be **Win32** to match the supplied `glut32.lib` and `glut32.dll`).
3. Build the solution (`Ctrl+Shift+B`). Each project's post-build event automatically copies `Common\glut32.dll` to the output directory.
4. Right-click any of the three projects (`Problem1_CircleRasterization`, `Problem2_BestFitCircle`, or `ExtraCredit_BestFitEllipse`) -> **Set as Startup Project**, then press **F5** to run.

### Option B: CMake (Windows / Linux / macOS)

```bash
# On Linux (Ubuntu/Debian), ensure FreeGLUT & OpenGL dev headers are installed:
# sudo apt-get install freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev

mkdir build && cd build
cmake ..
cmake --build .

# Run standalone unit tests (no display required):
./ArticulusUnitTests

# Run interactive applications:
./Problem1_CircleRasterization
./Problem2_BestFitCircle
./ExtraCredit_BestFitEllipse
```

---

## Controls

### Problem 1 – Circle Rasterization
| Input | Action |
|---|---|
| **Left-Click + Drag** | Resets previous result, sets exact (un-snapped) circle center at press location, and dynamically previews radius while dragging |
| **Release Left Button** | Rasterizes the circle onto the 20×20 grid, highlights nearest-neighbor points in blue, draws original circle (thick blue) and inner/outer bounding circles (thin red) |
| **`C` / `c`** | Clear grid and circles |
| **`ESC`** | Exit |

### Problem 2 – Best-Fit Circle
| Input | Action |
|---|---|
| **Left-Click on grid point** | Toggles grid point between gray (unselected) and blue (selected) |
| **`G` / `g`** | Computes and renders the best-fit circle for all selected points (logs center, radius, and RMS error to console) |
| **`C` / `c`** | Resets all grid points to gray and clears the fitted circle |
| **`ESC`** | Exit |

### Extra Credit – Best-Fit Ellipse
| Input | Action |
|---|---|
| **Left-Click on grid point** | Toggles grid point between gray and blue |
| **`G` / `g`** | Computes and renders the best-fit rotated ellipse for all selected points (requires ≥ 5 non-collinear points) |
| **`C` / `c`** | Resets all grid points to gray and clears the fitted ellipse |
| **`ESC`** | Exit |

---

## Algorithm & Complexity Summary

| Operation | Algorithm | Time Complexity |
|---|---|---|
| Grid generation & rendering | 20×20 logical lattice via `CoordinateMapper` | $O(N^2)$ ($N = 20$) |
| Mouse click -> nearest grid point | Direct lattice rounding in logical grid space | $O(1)$ |
| Problem 1 circle rasterization | Scanline annular interval traversal (`|d - r| <= 0.5`) | $O(r)$ |
| Problem 1 inner/outer radii | Min/max radial distance over $k$ selected points | $O(k)$ |
| Problem 2 best-fit circle | Centroid-shifted Kåsa 3×3 + Levenberg-Marquardt geometric refinement | $O(n)$ per iteration |
| Extra credit best-fit ellipse | Halíř & Flusser (1998) reduced 3×3 eigenproblem via exact cubic roots | $O(n)$ |

See [Documentation/Algorithm_Explanation.md](Documentation/Algorithm_Explanation.md) for full mathematical derivations and [Documentation/Testing_Report.md](Documentation/Testing_Report.md) for verification results.
