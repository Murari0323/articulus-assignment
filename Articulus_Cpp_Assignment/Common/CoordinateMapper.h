#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"

//! Maps bidirectionally between the logical 20x20 grid coordinate space
//! (where grid points sit at integer coordinates [0..cols-1] x [0..rows-1])
//! and the canvas pixel coordinate space ([0..width] x [0..height], Y-down).
//! Preserves a 1:1 aspect ratio and centers the grid with uniform margins
//! even when the window is resized to a non-square aspect ratio.
class CoordinateMapper
{
public:
    CoordinateMapper(int gridCols, int gridRows, int canvasWidth, int canvasHeight);

    //! Recompute mapping parameters when the canvas window is resized.
    void updateCanvasSize(int canvasWidth, int canvasHeight);

    //! Convert a point in logical grid space to canvas pixel space.
    Geometry::Point2D gridToCanvas(const Geometry::Point2D& gridPoint) const;

    //! Convert a point in canvas pixel space to continuous logical grid space.
    Geometry::Point2D canvasToGrid(const Geometry::Point2D& canvasPoint) const;

    //! Convert a scalar distance/radius from logical grid units to canvas pixels.
    double gridLengthToCanvas(double gridLength) const;

    //! Convert a scalar distance/radius from canvas pixels to logical grid units.
    double canvasLengthToGrid(double canvasLength) const;

    //! Return the pixel spacing between adjacent grid points.
    double getCellSize() const { return _cellSize; }

    int getGridCols() const { return _gridCols; }
    int getGridRows() const { return _gridRows; }

private:
    int _gridCols;
    int _gridRows;
    int _canvasWidth;
    int _canvasHeight;
    double _cellSize;
    double _originX;
    double _originY;
};

#endif // CoordinateMapper_h
