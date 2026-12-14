#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

const double CircleRasterizer::HALF_CELL_TOLERANCE = 0.5;

namespace
{
    void evaluateRange(int row,
                       int colStart,
                       int colEnd,
                       const Geometry::Circle2D& circle,
                       double tolerance,
                       std::vector<GridIndex>& selected,
                       double& minDist,
                       double& maxDist)
    {
        const double dy = static_cast<double>(row) - circle.center.y;
        const double dySq = dy * dy;

        for (int col = colStart; col <= colEnd; ++col) {
            const double dx = static_cast<double>(col) - circle.center.x;
            const double d = std::sqrt(dx * dx + dySq);
            if (std::fabs(d - circle.radius) <= tolerance) {
                selected.push_back(GridIndex(col, row));
                if (d < minDist) {
                    minDist = d;
                }
                if (d > maxDist) {
                    maxDist = d;
                }
            }
        }
    }
}

CircleRasterizationResult CircleRasterizer::rasterize(const Geometry::Circle2D& circle,
                                                      int gridCols,
                                                      int gridRows)
{
    CircleRasterizationResult result;
    result.originalCircle = circle;

    if (gridCols <= 0 || gridRows <= 0 ||
        !std::isfinite(circle.center.x) ||
        !std::isfinite(circle.center.y) ||
        !std::isfinite(circle.radius) ||
        circle.radius <= Geometry::EPSILON) {
        return result;
    }

    const double tol = HALF_CELL_TOLERANCE + 1e-9;
    const double rOuterBand = circle.radius + tol;
    const double rInnerBand = (circle.radius > tol) ? (circle.radius - tol) : 0.0;
    const double rOuterBandSq = rOuterBand * rOuterBand;
    const double rInnerBandSq = rInnerBand * rInnerBand;

    const int minRow = (std::max)(0, static_cast<int>(std::ceil(circle.center.y - rOuterBand)));
    const int maxRow = (std::min)(gridRows - 1, static_cast<int>(std::floor(circle.center.y + rOuterBand)));

    double minDist = (std::numeric_limits<double>::max)();
    double maxDist = 0.0;

    // O(r) scanline traversal: for each row intersecting the annulus, compute the exact
    // horizontal x-interval(s) between the outer and inner band radii, skipping the interior.
    for (int row = minRow; row <= maxRow; ++row) {
        const double dy = static_cast<double>(row) - circle.center.y;
        const double dySq = dy * dy;
        const double outerRem = rOuterBandSq - dySq;
        if (outerRem < 0.0) {
            continue;
        }

        const double outerSpan = std::sqrt(outerRem);
        const int xLeft = (std::max)(0, static_cast<int>(std::ceil(circle.center.x - outerSpan)));
        const int xRight = (std::min)(gridCols - 1, static_cast<int>(std::floor(circle.center.x + outerSpan)));
        if (xLeft > xRight) {
            continue;
        }

        if (rInnerBand > 0.0 && dySq < rInnerBandSq) {
            const double innerSpan = std::sqrt(rInnerBandSq - dySq);
            const int leftEnd = (std::min)(xRight, static_cast<int>(std::floor(circle.center.x - innerSpan)));
            const int rightStartRaw = (std::max)(xLeft, static_cast<int>(std::ceil(circle.center.x + innerSpan)));
            const int rightStart = (std::max)(rightStartRaw, leftEnd + 1);

            if (xLeft <= leftEnd) {
                evaluateRange(row, xLeft, leftEnd, circle, tol, result.selectedPoints, minDist, maxDist);
            }
            if (rightStart <= xRight) {
                evaluateRange(row, rightStart, xRight, circle, tol, result.selectedPoints, minDist, maxDist);
            }
        } else {
            evaluateRange(row, xLeft, xRight, circle, tol, result.selectedPoints, minDist, maxDist);
        }
    }

    // Fallback for tiny circles (e.g., center at (9.5, 9.5) with radius < 0.2)
    // that fall entirely between lattice points: select the closest lattice corner(s)
    // if the center lies inside or adjacent to the grid.
    if (result.selectedPoints.empty()) {
        const int c0 = (std::max)(0, (std::min)(gridCols - 1, static_cast<int>(std::floor(circle.center.x))));
        const int c1 = (std::max)(0, (std::min)(gridCols - 1, static_cast<int>(std::ceil(circle.center.x))));
        const int r0 = (std::max)(0, (std::min)(gridRows - 1, static_cast<int>(std::floor(circle.center.y))));
        const int r1 = (std::max)(0, (std::min)(gridRows - 1, static_cast<int>(std::ceil(circle.center.y))));

        double bestErr = (std::numeric_limits<double>::max)();
        for (int row = r0; row <= r1; ++row) {
            for (int col = c0; col <= c1; ++col) {
                const double d = Geometry::distance(
                    Geometry::Point2D(static_cast<double>(col), static_cast<double>(row)),
                    circle.center);
                const double err = std::fabs(d - circle.radius);
                if (err < bestErr) {
                    bestErr = err;
                }
            }
        }

        // Only attach fallback points if the circle is actually near the grid
        if (bestErr <= 1.0) {
            for (int row = r0; row <= r1; ++row) {
                for (int col = c0; col <= c1; ++col) {
                    const double d = Geometry::distance(
                        Geometry::Point2D(static_cast<double>(col), static_cast<double>(row)),
                        circle.center);
                    if (std::fabs(std::fabs(d - circle.radius) - bestErr) <= 1e-9) {
                        result.selectedPoints.push_back(GridIndex(col, row));
                        if (d < minDist) {
                            minDist = d;
                        }
                        if (d > maxDist) {
                            maxDist = d;
                        }
                    }
                }
            }
        }
    }

    result.valid = true;
    if (!result.selectedPoints.empty()) {
        result.innerCircle = Geometry::Circle2D(circle.center, minDist);
        result.outerCircle = Geometry::Circle2D(circle.center, maxDist);
    } else {
        result.innerCircle = Geometry::Circle2D(circle.center, 0.0);
        result.outerCircle = Geometry::Circle2D(circle.center, 0.0);
    }

    return result;
}
