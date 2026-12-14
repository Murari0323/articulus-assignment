#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
    double cubeRoot(double v)
    {
        return (v >= 0.0) ? std::pow(v, 1.0 / 3.0) : -std::pow(-v, 1.0 / 3.0);
    }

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

    //! Solve monic cubic x^3 + p*x^2 + q*x + r = 0 for all real roots,
    //! followed by Newton-Raphson polishing to double precision.
    std::vector<double> solveCubicRealRoots(double p, double q, double r)
    {
        const double p3 = p / 3.0;
        const double A = q - p * p / 3.0;
        const double B = (2.0 * p * p * p) / 27.0 - (p * q) / 3.0 + r;

        const double halfB = 0.5 * B;
        const double thirdA = A / 3.0;
        const double disc = halfB * halfB + thirdA * thirdA * thirdA;

        std::vector<double> roots;
        if (disc > 1e-14) {
            // One real root (Cardano)
            const double sqrtDisc = std::sqrt(disc);
            const double t = cubeRoot(-halfB + sqrtDisc) + cubeRoot(-halfB - sqrtDisc);
            roots.push_back(t - p3);
        } else {
            // Three real roots (Vieta trigonometric form)
            const double negThirdA = (thirdA < 0.0) ? -thirdA : 0.0;
            const double rho = std::sqrt(negThirdA);
            if (rho <= 1e-15) {
                roots.push_back(-p3);
            } else {
                double cosPhi = -halfB / (rho * rho * rho);
                cosPhi = (std::max)(-1.0, (std::min)(1.0, cosPhi));
                const double phi = std::acos(cosPhi);
                for (int k = 0; k < 3; ++k) {
                    const double angle = (phi + 2.0 * Geometry::PI * static_cast<double>(k)) / 3.0;
                    roots.push_back(2.0 * rho * std::cos(angle) - p3);
                }
            }
        }

        // Newton-Raphson polish for each root
        for (std::size_t i = 0; i < roots.size(); ++i) {
            double x = roots[i];
            for (int iter = 0; iter < 12; ++iter) {
                const double fx = ((x + p) * x + q) * x + r;
                const double dfx = (3.0 * x + 2.0 * p) * x + q;
                if (std::fabs(dfx) <= 1e-15) {
                    break;
                }
                const double step = fx / dfx;
                x -= step;
                if (std::fabs(step) <= 1e-14) {
                    break;
                }
            }
            roots[i] = x;
        }

        return roots;
    }

    void cross3(const double a[3], const double b[3], double out[3])
    {
        out[0] = a[1] * b[2] - a[2] * b[1];
        out[1] = a[2] * b[0] - a[0] * b[2];
        out[2] = a[0] * b[1] - a[1] * b[0];
    }

    double norm3(const double v[3])
    {
        return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    }

    //! Compute unit nullspace vector of a singular 3x3 matrix K = M - lambda * I
    //! by selecting the largest-norm cross product of pairs of rows.
    bool computeNullVector3x3(const double K[3][3], double v[3])
    {
        double c01[3], c02[3], c12[3];
        cross3(K[0], K[1], c01);
        cross3(K[0], K[2], c02);
        cross3(K[1], K[2], c12);

        const double n01 = norm3(c01);
        const double n02 = norm3(c02);
        const double n12 = norm3(c12);

        const double* best = c01;
        double bestNorm = n01;
        if (n02 > bestNorm) {
            best = c02;
            bestNorm = n02;
        }
        if (n12 > bestNorm) {
            best = c12;
            bestNorm = n12;
        }

        if (bestNorm <= 1e-15) {
            return false;
        }

        v[0] = best[0] / bestNorm;
        v[1] = best[1] / bestNorm;
        v[2] = best[2] / bestNorm;
        return true;
    }
}

EllipseFitResult EllipseFitter::fit(const std::vector<Geometry::Point2D>& points)
{
    EllipseFitResult result;

    if (points.size() < MIN_POINTS_REQUIRED) {
        result.message = "At least 5 points are required to fit an ellipse.";
        return result;
    }

    const std::vector<Geometry::Point2D> uniquePts = deduplicatePoints(points);
    if (uniquePts.size() < MIN_POINTS_REQUIRED) {
        result.message = "At least 5 distinct points are required to fit an ellipse.";
        return result;
    }

    const double n = static_cast<double>(uniquePts.size());

    // Step 1: Normalize coordinates (centroid shift + RMS isotropic scaling)
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        meanX += uniquePts[i].x;
        meanY += uniquePts[i].y;
    }
    meanX /= n;
    meanY /= n;

    double suu = 0.0, suv = 0.0, svv = 0.0;
    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double dx = uniquePts[i].x - meanX;
        const double dy = uniquePts[i].y - meanY;
        suu += dx * dx;
        suv += dx * dy;
        svv += dy * dy;
    }

    const double trace = suu + svv;
    const double covDet = suu * svv - suv * suv;
    if (trace <= Geometry::EPSILON || covDet <= 1e-10 * trace * trace) {
        result.message = "Selected points are collinear; cannot fit an ellipse.";
        return result;
    }

    const double scale = std::sqrt(trace / n);
    if (scale <= Geometry::EPSILON) {
        result.message = "Selected points have zero spread.";
        return result;
    }

    // Step 2: Build 3x3 scatter blocks S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2
    // where D1 = [x^2, x*y, y^2], D2 = [x, y, 1] in normalized coordinates.
    double S1[3][3] = { { 0.0 } };
    double S2[3][3] = { { 0.0 } };
    double S3[3][3] = { { 0.0 } };

    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double x = (uniquePts[i].x - meanX) / scale;
        const double y = (uniquePts[i].y - meanY) / scale;

        const double d1[3] = { x * x, x * y, y * y };
        const double d2[3] = { x, y, 1.0 };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1[r][c] += d1[r] * d1[c];
                S2[r][c] += d1[r] * d2[c];
                S3[r][c] += d2[r] * d2[c];
            }
        }
    }

    // Step 3: Compute T = -S3^-1 * S2^T and reduced scatter Mred = S1 + S2 * T
    double invS3[3][3];
    if (!Geometry::invertMatrix3x3(S3, invS3, 1e-12)) {
        result.message = "Degenerate point distribution (singular linear scatter matrix).";
        return result;
    }

    double T[3][3] = { { 0.0 } };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += invS3[r][k] * S2[c][k]; // S2^T[k][c] = S2[c][k]
            }
            T[r][c] = -sum;
        }
    }

    double Mred[3][3] = { { 0.0 } };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = S1[r][c];
            for (int k = 0; k < 3; ++k) {
                sum += S2[r][k] * T[k][c];
            }
            Mred[r][c] = sum;
        }
    }

    // Step 4: Form M = C1^-1 * Mred, where C1^-1 = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]]
    double M[3][3];
    for (int c = 0; c < 3; ++c) {
        M[0][c] =  0.5 * Mred[2][c];
        M[1][c] = -1.0 * Mred[1][c];
        M[2][c] =  0.5 * Mred[0][c];
    }

    // Step 5: Compute characteristic polynomial det(lambda*I - M) = lambda^3 + p*lambda^2 + q*lambda + r
    const double trM = M[0][0] + M[1][1] + M[2][2];
    const double minorSum =
        (M[0][0] * M[1][1] - M[0][1] * M[1][0]) +
        (M[0][0] * M[2][2] - M[0][2] * M[2][0]) +
        (M[1][1] * M[2][2] - M[1][2] * M[2][1]);
    const double detM =
        M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
        M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

    const std::vector<double> eigenvalues = solveCubicRealRoots(-trM, minorSum, -detM);

    // Step 6: Find the eigenvector a1 = (a, b, c) satisfying the ellipse constraint 4*a*c - b^2 > 0
    bool foundEllipseVec = false;
    double bestA1[3] = { 0.0, 0.0, 0.0 };
    double bestCost = (std::numeric_limits<double>::max)();

    for (std::size_t idx = 0; idx < eigenvalues.size(); ++idx) {
        const double lam = eigenvalues[idx];
        double K[3][3];
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                K[r][c] = M[r][c] - ((r == c) ? lam : 0.0);
            }
        }

        double v[3];
        if (!computeNullVector3x3(K, v)) {
            continue;
        }

        const double cond = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (cond > 1e-12) {
            // Compute quadratic form cost v^T * Mred * v / cond
            double cost = 0.0;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    cost += v[r] * Mred[r][c] * v[c];
                }
            }
            cost /= cond;

            if (!foundEllipseVec || cost < bestCost) {
                foundEllipseVec = true;
                bestCost = cost;
                bestA1[0] = v[0];
                bestA1[1] = v[1];
                bestA1[2] = v[2];
            }
        }
    }

    if (!foundEllipseVec) {
        result.message = "Could not find a valid elliptical conic for the selected points.";
        return result;
    }

    // Step 7: Recover linear coefficients a2 = (d, e, f) = T * a1
    double a2[3] = { 0.0, 0.0, 0.0 };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            a2[r] += T[r][c] * bestA1[c];
        }
    }

    double a = bestA1[0];
    double b = bestA1[1];
    double c = bestA1[2];
    double d = a2[0];
    double e = a2[1];
    double f = a2[2];

    // Normalize sign so that a > 0 (and hence c > 0 since 4ac - b^2 > 0)
    if (a < 0.0) {
        a = -a; b = -b; c = -c;
        d = -d; e = -e; f = -f;
    }

    // Step 8: Extract geometric ellipse parameters (center, semi-axes, rotation)
    const double det2 = 4.0 * a * c - b * b;
    if (!std::isfinite(det2) || det2 <= 1e-12) {
        result.message = "Conic is degenerate (not a real ellipse).";
        return result;
    }

    // Solve [2a, b; b, 2c] * [uc; vc] = [-d; -e]
    const double uc = (-2.0 * c * d + b * e) / det2;
    const double vc = (b * d - 2.0 * a * e) / det2;

    const double fc = a * uc * uc + b * uc * vc + c * vc * vc + d * uc + e * vc + f;
    if (!std::isfinite(fc) || fc >= -1e-12) {
        result.message = "Fitted conic has imaginary or zero semi-axes.";
        return result;
    }

    double theta = 0.5 * std::atan2(b, a - c);
    const double cosT = std::cos(theta);
    const double sinT = std::sin(theta);

    const double aPrime = a * cosT * cosT + b * cosT * sinT + c * sinT * sinT;
    const double cPrime = a * sinT * sinT - b * cosT * sinT + c * cosT * cosT;

    if (aPrime <= 1e-12 || cPrime <= 1e-12) {
        result.message = "Principal curvatures are non-positive; not a valid ellipse.";
        return result;
    }

    double semiX = std::sqrt(-fc / aPrime) * scale;
    double semiY = std::sqrt(-fc / cPrime) * scale;

    // Canonicalize so semiAxisX >= semiAxisY and theta in [-pi/2, pi/2)
    if (semiY > semiX) {
        std::swap(semiX, semiY);
        theta += 0.5 * Geometry::PI;
    }
    while (theta >= 0.5 * Geometry::PI) {
        theta -= Geometry::PI;
    }
    while (theta < -0.5 * Geometry::PI) {
        theta += Geometry::PI;
    }

    const double cx = meanX + scale * uc;
    const double cy = meanY + scale * vc;

    if (!std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(semiX) || !std::isfinite(semiY) ||
        !std::isfinite(theta) ||
        semiX <= Geometry::EPSILON || semiY <= Geometry::EPSILON ||
        semiX > 1e5 || semiY > 1e5) {
        result.message = "Fitted ellipse parameters are numerically unstable.";
        return result;
    }

    // Compute normalized algebraic RMS residual
    double sseAlg = 0.0;
    for (std::size_t i = 0; i < uniquePts.size(); ++i) {
        const double x = (uniquePts[i].x - meanX) / scale;
        const double y = (uniquePts[i].y - meanY) / scale;
        const double val = a * x * x + b * x * y + c * y * y + d * x + e * y + f;
        sseAlg += val * val;
    }

    result.valid = true;
    result.ellipse = Geometry::Ellipse2D(Geometry::Point2D(cx, cy), semiX, semiY, theta);
    result.rmsAlgebraicError = std::sqrt(sseAlg / n);
    result.message = "Best-fit ellipse computed successfully.";
    return result;
}
