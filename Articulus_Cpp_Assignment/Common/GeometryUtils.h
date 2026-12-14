#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cmath>

namespace Geometry
{
    static const double PI = 3.14159265358979323846;
    static const double EPSILON = 1e-9;

    //! 2D point in either logical grid space or canvas pixel space.
    struct Point2D
    {
        double x;
        double y;

        Point2D() : x(0.0), y(0.0) {}
        Point2D(double px, double py) : x(px), y(py) {}
    };

    //! 2D circle represented by floating-point center and radius.
    struct Circle2D
    {
        Point2D center;
        double radius;

        Circle2D() : center(), radius(0.0) {}
        Circle2D(const Point2D& c, double r) : center(c), radius(r) {}
    };

    //! 2D rotated ellipse represented by center, semi-axes, and rotation angle (radians).
    struct Ellipse2D
    {
        Point2D center;
        double semiAxisX;
        double semiAxisY;
        double angleRadians;

        Ellipse2D()
            : center()
            , semiAxisX(0.0)
            , semiAxisY(0.0)
            , angleRadians(0.0)
        {
        }

        Ellipse2D(const Point2D& c, double rx, double ry, double angle)
            : center(c)
            , semiAxisX(rx)
            , semiAxisY(ry)
            , angleRadians(angle)
        {
        }
    };

    //! RGB color triplet (0-255 per channel).
    struct ColorRGB
    {
        unsigned char r;
        unsigned char g;
        unsigned char b;
    };

    // Centralized visual palette constants
    static const ColorRGB COLOR_GRID_GRAY           = { 175, 175, 175 };
    static const ColorRGB COLOR_SELECTED_BLUE       = {   0,   0, 255 };
    static const ColorRGB COLOR_ORIGINAL_CIRCLE     = {   0,   0, 160 };
    static const ColorRGB COLOR_BOUND_CIRCLE_RED    = { 235,   0,   0 };
    static const ColorRGB COLOR_PREVIEW_CIRCLE      = {  70, 110, 220 };
    static const ColorRGB COLOR_FITTED_SHAPE        = {   0,   0, 200 };

    //! Compute squared Euclidean distance between two points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Compute Euclidean distance between two points.
    double distance(const Point2D& a, const Point2D& b);

    //! Solve a 3x3 linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \return true if the system is well-conditioned and solved; false if singular.
    bool solveLinearSystem3x3(const double A[3][3],
                              const double b[3],
                              double x[3],
                              double pivotTolerance = 1e-12);

    //! Compute the inverse of a 3x3 matrix using exact cofactor expansion.
    //! \return true if invertible; false if singular.
    bool invertMatrix3x3(const double A[3][3],
                         double invA[3][3],
                         double detTolerance = 1e-12);
}

#endif // GeometryUtils_h
