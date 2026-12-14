# Testing & Verification Report

## 1. Automated Mathematical & Algorithmic Verification

The core geometry, rasterization, circle-fitting, and ellipse-fitting modules are completely decoupled from OpenGL/GLUT and tested by `Tests/unit_tests.cpp` as well as numerical cross-verification.

| Test Case | Description | Expected Result | Actual Result | Status |
|---|---|---|---|---|
| **Coordinate Mapping** | 400×400 grid layout & sub-grid round-trip | `(0,0)->(10,10)`, `(19,19)->(390,390)`, round-trip error `< 1e-9` | Exact match | **PASS** |
| **Non-Square Resize** | Resize canvas to 800×400 | 1:1 aspect ratio preserved (`cellSize = 20`) | `cellSize = 20.0` | **PASS** |
| **Grid Hit-Testing** | Click near `(5,7)` vs. equidistant `(5.5,7.5)` | Selects `(5,7)`, rejects `(5.5,7.5)` | Exact match | **PASS** |
| **P1: $O(r)$ vs $O(N^2)$** | 5 diverse circles (off-grid, small, large, boundary-clipped) | Selected point sets identical to brute force | 100% identical | **PASS** |
| **P1: Inner/Outer Bounds** | Verify $r_{\text{inner}} = \min d_i$ and $r_{\text{outer}} = \max d_i$ | Exact match to `< 1e-9` | Exact match | **PASS** |
| **P1: Zero-Radius Safety** | Click without drag (`r = 0`) | Safely rejected, no crash | `valid = false` | **PASS** |
| **P1: Tiny Between-Cell Circle** | Center `(9.5, 9.5)`, `r = 0.1` | Fallback selects 4 symmetric corners | 4 corners selected | **PASS** |
| **P2: Insufficient Points** | 0, 1, and 2 points | Rejected with diagnostic message | Rejected cleanly | **PASS** |
| **P2: Collinear Points** | `(1,1), (5,5), (9,9)` | Rejected by scale-invariant covariance check | Rejected cleanly | **PASS** |
| **P2: Exact Partial Arc** | 8 points on circle `(10.4, 8.7), r=5.3` | Exact recovery `< 1e-4` | RMS `5.44e-16` | **PASS** |
| **P2: Duplicate Points** | Repeated points in input vector | Deduplicated cleanly, same fit | Exact match | **PASS** |
| **EC: Insufficient / Collinear** | 4 points and 5 collinear points | Rejected with diagnostic message | Rejected cleanly | **PASS** |
| **EC: Horizontal Ellipse** | `a=7.0, b=4.0, angle=0°` | Exact parameter recovery | `< 1e-5` error | **PASS** |
| **EC: Rotated Ellipse** | `a=6.5, b=3.2, angle=32°` & `-45°` | Exact center, axes, and angle | `< 1e-5` error | **PASS** |
| **EC: Circular Input** | `a=5.0, b=5.0` | Cleanly recovers `a ≈ b ≈ 5.0` | `< 1e-5` error | **PASS** |

---

## 2. Visual Verification Outputs

Rendered visual outputs are included in `Documentation/Screenshots/`:

1. `Initial_Grid.png` — 20×20 evenly spaced gray grid points on white background.
2. `Circle_Rasterization.png` — Problem 1: off-grid circle `(12.42, 8.65), r=6.25` with blue highlighted grid points, thick dark-blue original circle, and thin red inner/outer bounding circles.
3. `Selected_Points.png` — Problem 2: user-toggled blue points on the 20×20 grid.
4. `Best_Fit_Circle.png` — Problem 2: best-fit circle (`center=(10.056, 9.731), r=5.501, RMS=0.2048`) drawn over selected points.
5. `Best_Fit_Ellipse.png` — Extra Credit: best-fit rotated ellipse (`center=(9.909, 9.583), a=7.087, b=4.304, angle=42.21°`) drawn over selected points.

---

## 3. Interactive GUI Checklist (Visual Studio Build Verification)

When opening `ArticulusAssignment.sln` in Visual Studio (Win32):
- [ ] Build `Problem1_CircleRasterization`, `Problem2_BestFitCircle`, and `ExtraCredit_BestFitEllipse` with `/W4` (zero warnings/errors).
- [ ] Verify Problem 1 left-click drag preview, release rasterization, and second-drag reset.
- [ ] Verify Problem 2 point click toggle (gray <-> blue), `G` fit, `C` clear, and collinear/insufficient point handling.
- [ ] Verify Extra Credit `G` rotated ellipse fit and `C` clear.
- [ ] Verify window resize preserves 1:1 grid aspect ratio and `ESC` exits cleanly.
