#ifndef GridModel_h
#define GridModel_h

#include "GeometryUtils.h"
#include <vector>

//! Represents a single discrete grid lattice point in logical coordinates.
struct GridIndex
{
    int col;
    int row;

    GridIndex() : col(-1), row(-1) {}
    GridIndex(int c, int r) : col(c), row(r) {}

    bool isValid() const { return col >= 0 && row >= 0; }
};

//! Manages the 20x20 logical grid of points and their selection states.
//! Operates strictly in logical grid space ([0..cols-1] x [0..rows-1]),
//! completely decoupled from OpenGL/canvas pixel dimensions.
class GridModel
{
public:
    static const int DEFAULT_GRID_SIZE = 20;

    explicit GridModel(int cols = DEFAULT_GRID_SIZE, int rows = DEFAULT_GRID_SIZE);

    int getCols() const { return _cols; }
    int getRows() const { return _rows; }
    int getTotalPoints() const { return _cols * _rows; }

    //! Check whether (col, row) lies inside the grid bounds.
    bool isInBounds(int col, int row) const;

    //! Query selection state of a grid point.
    bool isSelected(int col, int row) const;

    //! Set selection state of a grid point.
    void setSelected(int col, int row, bool selected);

    //! Toggle selection state of a grid point and return its new state.
    bool toggleSelected(int col, int row);

    //! Reset all grid points to unselected (gray).
    void clearSelection();

    //! Return the logical grid coordinates of all currently selected points.
    std::vector<Geometry::Point2D> getSelectedPoints() const;

    //! Return the count of currently selected points.
    int getSelectedCount() const;

    //! Find the nearest grid point to a continuous logical grid coordinate
    //! if it lies within maxDistanceGridUnits (default 0.45 grid units).
    //! Runs in O(1) time by rounding to the nearest integer lattice point.
    //! Returns an invalid GridIndex (-1, -1) if outside bounds or threshold.
    GridIndex findNearestPoint(const Geometry::Point2D& gridCoord,
                               double maxDistanceGridUnits = 0.45) const;

private:
    int toFlatIndex(int col, int row) const { return row * _cols + col; }

    int _cols;
    int _rows;
    std::vector<bool> _selected;
};

#endif // GridModel_h
