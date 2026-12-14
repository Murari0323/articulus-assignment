# Algorithm & Mathematical Design Explanation

This document explains the mathematical formulation, design choices, edge-case handling, and complexity of each module in the Articulus C++ Assignment.

---

## 1. Separation of Logical Grid Space and Canvas Space

A core design requirement is maintaining a strict separation between the **canvas pixel space** and the **20×20 logical grid space**:

- **Logical Grid Space**: Discrete grid points reside at integer coordinates $(i, j) \in \{0, 1, \dots, 19\}^2$ with unit spacing $1.0$. Continuous geometry (circle centers, radii, fitted circles, fitted ellipses) lives in $\mathbb{R}^2$ in this logical space — circle centers are **never snapped** to integer grid coordinates.
- **Canvas Pixel Space**: Given a window of dimensions $W \times H$, `CoordinateMapper` computes:
  $$s = \min\!\left(\frac{W}{20}, \frac{H}{20}\right), \quad o_x = \frac{W - 19s}{2}, \quad o_y = \frac{H - 19s}{2}$$
  so a logical point $(g_x, g_y)$ maps to $(o_x + g_x s,\ o_y + g_y s)$.
- **Benefits**:
  1. Preserves a 1:1 aspect ratio on arbitrary window resizes (circles never stretch into ellipses).
  2. Leaves a uniform half-cell margin around all four edges (matching the starter specification: for $400 \times 400$, $s = 20$ px and points sit at $10, 30, \dots, 390$).
  3. Enables $O(1)$ nearest-point hit-testing in `GridModel::findNearestPoint` by rounding $(g_x, g_y)$ to $(\lfloor g_x + 0.5 \rfloor, \lfloor g_y + 0.5 \rfloor)$ and checking Euclidean distance $\le 0.45$ grid units.

---

## 2. Problem 1 – Circle Rasterization (`CircleRasterizer`)

### Nearest-Neighbor Qualification Criterion
Given an arbitrary user-defined circle with continuous center $C = (c_x, c_y) \in \mathbb{R}^2$ and radius $r > 0$ in logical grid units, each integer lattice point $P = (i, j)$ has distance $d(P) = \|P - C\|_2$ and radial error:
$$e(P) = |d(P) - r|$$

A grid point $P$ qualifies as a **nearest neighbor to the circle** if and only if:
$$|d(P) - r| \le \frac{1}{2}$$

**Why $\frac{1}{2}$ grid unit?**
- Every integer grid point owns a unit Voronoi cell $[i - 0.5, i + 0.5] \times [j - 0.5, j + 0.5]$.
- Whenever the circumference crosses between two adjacent horizontal or vertical grid points separated by distance $1$, the closer grid point has radial distance $\le 0.5 \cos\theta \le 0.5$.
- This criterion guarantees an **8-connected, gap-free** ring of highlighted points for all circles with $r \ge 0.5$, naturally selects both straddling points when the circle passes directly through a midpoint, and handles arbitrary sub-grid centers identically to grid-aligned centers.

### $O(r)$ Scanline Annular Algorithm
Rather than scanning all $N^2 = 400$ grid points, `CircleRasterizer::rasterize` visits only points inside the annulus $R_{\text{in}} \le \|P - C\|_2 \le R_{\text{out}}$, where $R_{\text{out}} = r + 0.5$ and $R_{\text{in}} = \max(0, r - 0.5)$:

1. Clamp candidate rows to $[\max(0, \lceil c_y - R_{\text{out}} \rceil),\ \min(19, \lfloor c_y + R_{\text{out}} \rfloor)]$.
2. For each row $y$ with $\Delta y = y - c_y$:
   - Compute outer horizontal span $w_{\text{out}} = \sqrt{R_{\text{out}}^2 - \Delta y^2}$, giving $[x_L, x_R]$.
   - If $|\Delta y| < R_{\text{in}}$, compute inner horizontal span $w_{\text{in}} = \sqrt{R_{\text{in}}^2 - \Delta y^2}$ and split into two arc intervals $[x_L, \lfloor c_x - w_{\text{in}} \rfloor]$ and $[\lceil c_x + w_{\text{in}} \rceil, x_R]$, skipping the interior hole entirely.
3. Evaluate only those $O(r)$ candidate lattice points, recording all qualifying points while tracking $r_{\text{inner}}$ and $r_{\text{outer}}$ in a single pass.

### Inner and Outer Bounding Circles
Over the set of highlighted points $S = \{P_1, \dots, P_k\}$:
$$r_{\text{inner}} = \min_{P \in S} \|P - C\|_2, \qquad r_{\text{outer}} = \max_{P \in S} \|P - C\|_2$$
Both circles share the exact un-snapped center $C$. Every highlighted point lies on or between the two thin red circles, and every unhighlighted point lies strictly outside $[r_{\text{inner}}, r_{\text{outer}}]$.

### Edge Cases
- **Zero-radius click**: Ignored safely (`valid = false`, grid remains reset).
- **Tiny non-zero circle between 4 lattice points** (e.g., center $(9.5, 9.5)$, $r = 0.1$): Falls back to selecting the closest surrounding lattice corner(s) tied for minimum $|d - r|$.
- **Boundary-clipped circles**: Row and column intervals are clamped to $[0, 19]$.

---

## 3. Problem 2 – Best-Fit Circle (`CircleFitter`)

Fitting a circle to $n$ selected points $\{(x_i, y_i)\}_{i=1}^n$ is implemented as a **two-stage solver** combining algebraic speed with true geometric optimality.

### Preprocessing & Validation
1. Deduplicate identical points (within $10^{-6}$ distance) and require $n \ge 3$.
2. Shift coordinates by the centroid $(\bar{x}, \bar{y})$: $u_i = x_i - \bar{x},\ v_i = y_i - \bar{y}$.
3. **Scale-invariant collinearity test**: Compute the $2 \times 2$ scatter covariance determinant $\Delta = S_{uu} S_{vv} - S_{uv}^2$. If $\Delta \le 10^{-10}(S_{uu} + S_{vv})^2$, the points are collinear (or nearly collinear) and rejected cleanly.

### Stage 1: Centroid-Shifted Algebraic Least-Squares (Kåsa)
Expanding $(u - u_c)^2 + (v - v_c)^2 = r^2$ gives $u^2 + v^2 + Au + Bv + C = 0$ with $A = -2u_c$, $B = -2v_c$, $C = u_c^2 + v_c^2 - r^2$. Because $\sum u_i = \sum v_i = 0$, the $3 \times 3$ normal equations are:
$$\begin{pmatrix} S_{uu} & S_{uv} & 0 \\ S_{uv} & S_{vv} & 0 \\ 0 & 0 & n \end{pmatrix} \begin{pmatrix} A \\ B \\ C \end{pmatrix} = -\begin{pmatrix} S_{uuu} + S_{uvv} \\ S_{uuv} + S_{vvv} \\ S_{uu} + S_{vv} \end{pmatrix}$$
Solved via **Gaussian elimination with partial pivoting** (`Geometry::solveLinearSystem3x3`), yielding the initial estimate $(u_c, v_c, r)$.

### Stage 2: Geometric Least-Squares Refinement (Levenberg-Marquardt)
Algebraic fitting minimizes $\sum (d_i^2 - r^2)^2$, which is biased toward smaller radii when points span only a short arc. Stage 2 minimizes the true **orthogonal (Euclidean) least-squares objective**:
$$E(u_c, v_c, r) = \sum_{i=1}^n \left(\sqrt{(u_i - u_c)^2 + (v_i - v_c)^2} - r\right)^2$$
Using the exact $3 \times 3$ damped Gauss-Newton normal equations $(J^T J + \lambda I)\,\delta = -J^T \mathbf{e}$ with Jacobian row $J_i = \left[-\frac{u_i - u_c}{d_i},\ -\frac{v_i - v_c}{d_i},\ -1\right]$, the solver converges in ~5–15 iterations to machine precision, strictly reducing $E$ at every accepted step.

---

## 4. Extra Credit – Best-Fit Ellipse (`EllipseFitter`)

Implemented via the **Halíř & Flusser (1998)** numerically stable direct least-squares ellipse fitting algorithm (a singularity-free improvement of Fitzgibbon, Pilu & Fisher 1999) with **zero third-party linear algebra libraries**.

### Formulation
We fit the general conic $a x^2 + b x y + c y^2 + d x + e y + f = 0$ subject to the strict ellipse constraint $4ac - b^2 > 0$:

1. **Normalization**: Deduplicate points ($n \ge 5$), check non-collinearity, shift by centroid $(\bar{x}, \bar{y})$, and scale isotropically by RMS radius $s = \sqrt{\frac{1}{n}\sum((x_i - \bar{x})^2 + (y_i - \bar{y})^2)}$.
2. **Block Scatter Decomposition**: Split the design matrix into quadratic $D_1 = [\tilde{x}^2, \tilde{x}\tilde{y}, \tilde{y}^2]$ and linear $D_2 = [\tilde{x}, \tilde{y}, 1]$, forming $3 \times 3$ blocks $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$.
3. **Reduced $3 \times 3$ Eigenproblem**: Using $T = -S_3^{-1} S_2^T$ and $M_{\text{red}} = S_1 + S_2 T$, form:
   $$M = C_1^{-1} M_{\text{red}}, \qquad C_1^{-1} = \begin{pmatrix} 0 & 0 & \frac{1}{2} \\ 0 & -1 & 0 \\ \frac{1}{2} & 0 & 0 \end{pmatrix}$$
4. **Closed-Form $3 \times 3$ Eigensolver**:
   - Compute the characteristic cubic $\det(\lambda I - M) = \lambda^3 + p\lambda^2 + q\lambda + r = 0$.
   - Solve for all real roots using Cardano / Vieta trigonometric formulas followed by Newton-Raphson polishing.
   - For each real eigenvalue $\lambda$, extract the nullspace vector $\mathbf{a}_1 = (a, b, c)^T$ of $(M - \lambda I)$ via the largest-norm row cross product.
   - Select the eigenvector satisfying $4ac - b^2 > 0$ with minimum quadratic cost, and recover $\mathbf{a}_2 = (d, e, f)^T = T \mathbf{a}_1$.
5. **Conic-to-Geometric Conversion**:
   - Center $(u_c, v_c)$ from $\begin{pmatrix} 2a & b \\ b & 2c \end{pmatrix} \begin{pmatrix} u_c \\ v_c \end{pmatrix} = -\begin{pmatrix} d \\ e \end{pmatrix}$.
   - Rotation angle $\theta = \frac{1}{2}\operatorname{atan2}(b, a - c)$.
   - Principal curvatures $a' = a\cos^2\theta + b\cos\theta\sin\theta + c\sin^2\theta$ and $c' = a\sin^2\theta - b\cos\theta\sin\theta + c\cos^2\theta$.
   - Semi-axes $r_x = s\sqrt{-f_c / a'}$ and $r_y = s\sqrt{-f_c / c'}$, canonicalized so $r_x \ge r_y$ and $\theta \in [-\pi/2, \pi/2)$.
   - Rendered via `Canvas::drawEllipseF` with proper Y-down to OpenGL Y-up rotation mapping.
