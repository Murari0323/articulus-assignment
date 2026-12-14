#include "CircleFitter.h"
#include <cmath>
#include <vector>

namespace
{
    std::vector<Geometry::Point2D> deduplicatePoints(const std::vector<Geometry::Point2D>& points)
    {
        std::vector<Geometry::Point2D> uniquePts;
        uniquePts.reserve(points.size());
        for (std::size_t i = 0; i < points.size(); ++i) {
            bool duplicate = false;
            for (std::size_t j = 0; j < uniquePts.size(); ++j) {
                if (Geometry::distanceSquared(points[i], uniquePts[j]) <= 1e-12) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                uniquePts.push_back(points[i]);
            }
        }
        return uniquePts;
    }

    double computeGeometricSSE(const std::vector<Geometry::Point2D>& shiftedPts,
                               double uc,
                               double vc,
                               double r)
    {
        double sse = 0.0;
        for (std::size_t i = 0; i < shiftedPts.size(); ++i) {
            const double dx = shiftedPts[i].x - uc;
            const double dy = shiftedPts[i].y - vc;
            const double residual = std::sqrt(dx * dx + dy * dy) - r;
            sse += residual * residual;
        }
        return sse;
    }

    //! Refine circle parameters (uc, vc, r) in centroid-shifted coordinates using
    //! Levenberg-Marquardt damping on the 3x3 Gauss-Newton normal equations.
    void refineGeometricLM(const std::vector<Geometry::Point2D>& shiftedPts,
                           double& uc,
                           double& vc,
                           double& r)
    {
        static const int MAX_ITERATIONS = 50;
        static const double STEP_TOL = 1e-10;
        static const double MAX_VALID_RADIUS = 1e5;

        double lambda = 1e-3;
        double currentSSE = computeGeometricSSE(shiftedPts, uc, vc, r);

        for (int iter = 0; iter < MAX_ITERATIONS; ++iter) {
            double JTJ[3][3] = { { 0.0, 0.0, 0.0 },
                                 { 0.0, 0.0, 0.0 },
                                 { 0.0, 0.0, 0.0 } };
            double JTr[3] = { 0.0, 0.0, 0.0 };

            for (std::size_t i = 0; i < shiftedPts.size(); ++i) {
                const double dx = shiftedPts[i].x - uc;
                const double dy = shiftedPts[i].y - vc;
                const double dist = std::sqrt(dx * dx + dy * dy);
                if (dist <= Geometry::EPSILON) {
                    continue;
                }

                // Residual e_i = dist - r; Jacobian de_i / d[uc, vc, r]
                const double j0 = -dx / dist;
                const double j1 = -dy / dist;
                const double j2 = -1.0;
                const double err = dist - r;

                JTJ[0][0] += j0 * j0;
                JTJ[0][1] += j0 * j1;
                JTJ[0][2] += j0 * j2;
                JTJ[1][1] += j1 * j1;
                JTJ[1][2] += j1 * j2;
                JTJ[2][2] += j2 * j2;

                JTr[0] += j0 * err;
                JTr[1] += j1 * err;
                JTr[2] += j2 * err;
            }
            JTJ[1][0] = JTJ[0][1];
            JTJ[2][0] = JTJ[0][2];
            JTJ[2][1] = JTJ[1][2];

            // Damped normal equations: (J^T J + lambda * I) * delta = -J^T r
            double H[3][3];
            double rhs[3];
            for (int row = 0; row < 3; ++row) {
                for (int col = 0; col < 3; ++col) {
                    H[row][col] = JTJ[row][col];
                }
                H[row][row] += lambda;
                rhs[row] = -JTr[row];
            }

            double delta[3] = { 0.0, 0.0, 0.0 };
            if (!Geometry::solveLinearSystem3x3(H, rhs, delta, 1e-14)) {
                lambda *= 10.0;
                if (lambda > 1e12) {
                    break;
                }
                continue;
            }

            const double candUc = uc + delta[0];
            const double candVc = vc + delta[1];
            const double candR  = r  + delta[2];

            if (!std::isfinite(candUc) || !std::isfinite(candVc) || !std::isfinite(candR) ||
                candR <= Geometry::EPSILON || candR > MAX_VALID_RADIUS) {
                lambda *= 10.0;
                if (lambda > 1e12) {
                    break;
                }
                continue;
            }

            const double candSSE = computeGeometricSSE(shiftedPts, candUc, candVc, candR);
            if (candSSE < currentSSE) {
                const double stepNorm = std::sqrt(
                    delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
                uc = candUc;
                vc = candVc;
                r = candR;
                currentSSE = candSSE;
                lambda *= 0.3;
                if (lambda < 1e-12) {
                    lambda = 1e-12;
                }
                if (stepNorm < STEP_TOL) {
                    break;
                }
            } else {
                lambda *= 10.0;
                if (lambda > 1e12) {
                    break;
                }
            }
        }
    }
}

CircleFitResult CircleFitter::fit(const std::vector<Geometry::Point2D>& points)
{
    CircleFitResult result;

    if (points.size() < MIN_POINTS_REQUIRED) {
        result.message = "At least 3 points are required to fit a circle.";
        return result;
    }

    const std::vector<Geometry::Point2D> uniquePts = deduplicatePoints(points);
    if (uniquePts.size() < MIN_POINTS_REQUIRED) {
        result.message = "At least 3 distinct points are required to fit a circle.";
        return result;
    }

    const double n = static_cast<double>(uniquePts.size());

    // Compute centroid to center coordinates for numerical conditioning
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        meanX += uniquePts[i].x;
        meanY += uniquePts[i].y;
    }
    meanX /= n;
    meanY /= n;

    std::vector<Geometry::Point2D> shifted(uniquePts.size());
    double suu = 0.0, suv = 0.0, svv = 0.0;
    double suuu = 0.0, suvv = 0.0, suuv = 0.0, svvv = 0.0;

    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double u = uniquePts[i].x - meanX;
        const double v = uniquePts[i].y - meanY;
        shifted[i] = Geometry::Point2D(u, v);

        const double uu = u * u;
        const double vv = v * v;
        suu += uu;
        suv += u * v;
        svv += vv;
        suuu += uu * u;
        suvv += u * vv;
        suuv += uu * v;
        svvv += vv * v;
    }

    // Scale-invariant collinearity test via 2x2 covariance determinant
    const double trace = suu + svv;
    const double covDet = suu * svv - suv * suv;
    if (trace <= Geometry::EPSILON || covDet <= 1e-10 * trace * trace) {
        result.message = "Selected points are collinear (or nearly collinear); no unique circle exists.";
        return result;
    }

    // Stage 1: Build and solve the 3x3 algebraic least-squares normal equations
    //   u^2 + v^2 + A*u + B*v + C = 0
    // In centroid-shifted coordinates, sum(u) = 0 and sum(v) = 0.
    const double A[3][3] = {
        { suu, suv, 0.0 },
        { suv, svv, 0.0 },
        { 0.0, 0.0, n   }
    };
    const double rhs[3] = {
        -(suuu + suvv),
        -(suuv + svvv),
        -(suu  + svv)
    };

    double coeffs[3] = { 0.0, 0.0, 0.0 };
    if (!Geometry::solveLinearSystem3x3(A, rhs, coeffs, 1e-12)) {
        result.message = "Normal equation system is singular; cannot fit circle.";
        return result;
    }

    double uc = -0.5 * coeffs[0];
    double vc = -0.5 * coeffs[1];
    const double rSq = uc * uc + vc * vc - coeffs[2];
    if (!std::isfinite(rSq) || rSq <= Geometry::EPSILON) {
        result.message = "Computed circle radius is non-positive or non-finite.";
        return result;
    }

    double r = std::sqrt(rSq);
    if (!std::isfinite(r) || r > 1e5) {
        result.message = "Points are too close to collinear for a numerically stable circle fit.";
        return result;
    }

    // Stage 2: Refine via Levenberg-Marquardt geometric least-squares
    refineGeometricLM(shifted, uc, vc, r);

    const double cx = meanX + uc;
    const double cy = meanY + vc;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(r) || r <= Geometry::EPSILON) {
        result.message = "Circle fit produced non-finite parameters.";
        return result;
    }

    const double finalSSE = computeGeometricSSE(shifted, uc, vc, r);
    result.valid = true;
    result.circle = Geometry::Circle2D(Geometry::Point2D(cx, cy), r);
    result.rmsError = std::sqrt(finalSSE / n);
    result.message = "Best-fit circle computed successfully.";
    return result;
}
