#ifndef CircleFitter_h
#define CircleFitter_h

#include "../Common/GeometryUtils.h"
#include <string>
#include <vector>

//! Result of fitting a 2D circle to a set of points.
struct CircleFitResult
{
    bool valid;
    Geometry::Circle2D circle;
    double rmsError;
    std::string message;

    CircleFitResult()
        : valid(false)
        , circle()
        , rmsError(0.0)
        , message()
    {
    }
};

//! Fits a best-fit circle to a set of 2D points using a two-stage algorithm:
//!   Stage 1: Centroid-shifted Algebraic Least-Squares (Kasa) solved via
//!            3x3 Gaussian elimination with partial pivoting.
//!   Stage 2: Geometric (Orthogonal) Least-Squares refinement via
//!            Levenberg-Marquardt nonlinear optimization minimizing
//!            sum_i (dist(p_i, center) - r)^2.
//!
//! Operates purely on mathematical coordinates with zero OpenGL dependencies.
class CircleFitter
{
public:
    static const std::size_t MIN_POINTS_REQUIRED = 3;

    //! Compute the best-fit circle for the given points.
    static CircleFitResult fit(const std::vector<Geometry::Point2D>& points);
};

#endif // CircleFitter_h
