#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>

namespace Geometry
{
    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(distanceSquared(a, b));
    }

    bool solveLinearSystem3x3(const double A[3][3],
                              const double b[3],
                              double x[3],
                              double pivotTolerance)
    {
        double aug[3][4];
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                aug[r][c] = A[r][c];
            }
            aug[r][3] = b[r];
        }

        // Forward elimination with partial pivoting
        for (int col = 0; col < 3; ++col) {
            int pivotRow = col;
            double maxAbs = std::fabs(aug[col][col]);
            for (int r = col + 1; r < 3; ++r) {
                const double val = std::fabs(aug[r][col]);
                if (val > maxAbs) {
                    maxAbs = val;
                    pivotRow = r;
                }
            }

            if (maxAbs <= pivotTolerance) {
                return false;
            }

            if (pivotRow != col) {
                for (int c = col; c < 4; ++c) {
                    std::swap(aug[col][c], aug[pivotRow][c]);
                }
            }

            const double pivot = aug[col][col];
            for (int r = col + 1; r < 3; ++r) {
                const double factor = aug[r][col] / pivot;
                aug[r][col] = 0.0;
                for (int c = col + 1; c < 4; ++c) {
                    aug[r][c] -= factor * aug[col][c];
                }
            }
        }

        // Back substitution
        for (int r = 2; r >= 0; --r) {
            double sum = aug[r][3];
            for (int c = r + 1; c < 3; ++c) {
                sum -= aug[r][c] * x[c];
            }
            if (std::fabs(aug[r][r]) <= pivotTolerance) {
                return false;
            }
            x[r] = sum / aug[r][r];
            if (!std::isfinite(x[r])) {
                return false;
            }
        }

        return true;
    }

    bool invertMatrix3x3(const double A[3][3],
                         double invA[3][3],
                         double detTolerance)
    {
        const double c00 =  (A[1][1] * A[2][2] - A[1][2] * A[2][1]);
        const double c01 = -(A[1][0] * A[2][2] - A[1][2] * A[2][0]);
        const double c02 =  (A[1][0] * A[2][1] - A[1][1] * A[2][0]);

        const double c10 = -(A[0][1] * A[2][2] - A[0][2] * A[2][1]);
        const double c11 =  (A[0][0] * A[2][2] - A[0][2] * A[2][0]);
        const double c12 = -(A[0][0] * A[2][1] - A[0][1] * A[2][0]);

        const double c20 =  (A[0][1] * A[1][2] - A[0][2] * A[1][1]);
        const double c21 = -(A[0][0] * A[1][2] - A[0][2] * A[1][0]);
        const double c22 =  (A[0][0] * A[1][1] - A[0][1] * A[1][0]);

        const double det = A[0][0] * c00 + A[0][1] * c01 + A[0][2] * c02;
        if (!std::isfinite(det) || std::fabs(det) <= detTolerance) {
            return false;
        }

        const double invDet = 1.0 / det;
        invA[0][0] = c00 * invDet;
        invA[0][1] = c10 * invDet;
        invA[0][2] = c20 * invDet;

        invA[1][0] = c01 * invDet;
        invA[1][1] = c11 * invDet;
        invA[1][2] = c21 * invDet;

        invA[2][0] = c02 * invDet;
        invA[2][1] = c12 * invDet;
        invA[2][2] = c22 * invDet;

        return true;
    }
}
