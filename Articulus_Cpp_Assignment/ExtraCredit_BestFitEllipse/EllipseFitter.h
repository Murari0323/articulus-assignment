#ifndef EllipseFitter_h
#define EllipseFitter_h

#include "../Common/GeometryUtils.h"
#include <string>
#include <vector>

//! Result of fitting a 2D rotated ellipse to a set of points.
struct EllipseFitResult
{
    bool valid;
    Geometry::Ellipse2D ellipse;
    double rmsAlgebraicError;
    std::string message;

    EllipseFitResult()
        : valid(false)
        , ellipse()
        , rmsAlgebraicError(0.0)
        , message()
    {
    }
};

//! Fits a best-fit 2D ellipse to a set of points using the Halir & Flusser (1998)
//! numerically stable Direct Least-Squares Fitting of Ellipses algorithm
//! (a singularity-free formulation of Fitzgibbon, Pilu & Fisher).
//!
//! Guarantees an elliptical solution (4*a*c - b^2 > 0) with zero third-party libraries
//! by reducing the 6x6 constrained eigensystem to a 3x3 real eigenproblem solved via
//! exact depressed-cubic roots + Newton polishing.
class EllipseFitter
{
public:
    static const std::size_t MIN_POINTS_REQUIRED = 5;

    //! Compute the best-fit rotated ellipse for the given points.
    static EllipseFitResult fit(const std::vector<Geometry::Point2D>& points);
};

#endif // EllipseFitter_h
