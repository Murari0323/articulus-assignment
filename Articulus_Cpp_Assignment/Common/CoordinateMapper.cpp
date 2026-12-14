#include "CoordinateMapper.h"
#include <algorithm>

CoordinateMapper::CoordinateMapper(int gridCols, int gridRows, int canvasWidth, int canvasHeight)
    : _gridCols(gridCols > 0 ? gridCols : 1)
    , _gridRows(gridRows > 0 ? gridRows : 1)
    , _canvasWidth(canvasWidth > 0 ? canvasWidth : 1)
    , _canvasHeight(canvasHeight > 0 ? canvasHeight : 1)
    , _cellSize(1.0)
    , _originX(0.0)
    , _originY(0.0)
{
    updateCanvasSize(_canvasWidth, _canvasHeight);
}

void CoordinateMapper::updateCanvasSize(int canvasWidth, int canvasHeight)
{
    _canvasWidth = (canvasWidth > 0) ? canvasWidth : 1;
    _canvasHeight = (canvasHeight > 0) ? canvasHeight : 1;

    // Reserve a half-cell margin on all four sides:
    // total span = (cols - 1) cells + 1 cell margin = cols cells.
    const double cellX = static_cast<double>(_canvasWidth) / static_cast<double>(_gridCols);
    const double cellY = static_cast<double>(_canvasHeight) / static_cast<double>(_gridRows);
    _cellSize = (std::min)(cellX, cellY);
    if (_cellSize < Geometry::EPSILON) {
        _cellSize = 1.0;
    }

    const double gridSpanX = static_cast<double>(_gridCols - 1) * _cellSize;
    const double gridSpanY = static_cast<double>(_gridRows - 1) * _cellSize;

    _originX = (static_cast<double>(_canvasWidth) - gridSpanX) * 0.5;
    _originY = (static_cast<double>(_canvasHeight) - gridSpanY) * 0.5;
}

Geometry::Point2D CoordinateMapper::gridToCanvas(const Geometry::Point2D& gridPoint) const
{
    return Geometry::Point2D(
        _originX + gridPoint.x * _cellSize,
        _originY + gridPoint.y * _cellSize);
}

Geometry::Point2D CoordinateMapper::canvasToGrid(const Geometry::Point2D& canvasPoint) const
{
    return Geometry::Point2D(
        (canvasPoint.x - _originX) / _cellSize,
        (canvasPoint.y - _originY) / _cellSize);
}

double CoordinateMapper::gridLengthToCanvas(double gridLength) const
{
    return gridLength * _cellSize;
}

double CoordinateMapper::canvasLengthToGrid(double canvasLength) const
{
    return canvasLength / _cellSize;
}
