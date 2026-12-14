#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include <vector>

//! Output of Problem 1 circle rasterization in logical grid space.
struct CircleRasterizationResult
{
    bool valid;
    Geometry::Circle2D originalCircle;
    Geometry::Circle2D innerCircle;
    Geometry::Circle2D outerCircle;
    std::vector<GridIndex> selectedPoints;

    CircleRasterizationResult()
        : valid(false)
        , originalCircle()
        , innerCircle()
        , outerCircle()
        , selectedPoints()
    {
    }
};

//! Rasterizes an arbitrary continuous circle onto a discrete integer grid
//! using an O(r) scanline annular nearest-neighbor algorithm.
//!
//! Nearest-Neighbor Qualification Criterion:
//! In logical grid space (unit spacing = 1.0), a lattice point P = (i, j)
//! qualifies as a nearest neighbor to circle (C, r) if its radial distance
//! to the circumference satisfies |dist(P, C) - r| <= 0.5 (half a grid unit).
//! This guarantees an 8-connected, gap-free representation of the circumference
//! while remaining strictly invariant to sub-grid center placement.
class CircleRasterizer
{
public:
    static const double HALF_CELL_TOLERANCE;

    //! Rasterize the given circle (in logical grid coordinates) onto a cols x rows grid.
    //! \param circle    Original circle in continuous logical grid space (center not snapped).
    //! \param gridCols  Number of grid columns (e.g., 20).
    //! \param gridRows  Number of grid rows (e.g., 20).
    static CircleRasterizationResult rasterize(const Geometry::Circle2D& circle,
                                               int gridCols,
                                               int gridRows);
};

#endif // CircleRasterizer_h
