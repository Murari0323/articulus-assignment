#include "GridModel.h"
#include <cmath>

GridModel::GridModel(int cols, int rows)
    : _cols(cols > 0 ? cols : DEFAULT_GRID_SIZE)
    , _rows(rows > 0 ? rows : DEFAULT_GRID_SIZE)
    , _selected(static_cast<std::size_t>(_cols * _rows), false)
{
}

bool GridModel::isInBounds(int col, int row) const
{
    return col >= 0 && col < _cols && row >= 0 && row < _rows;
}

bool GridModel::isSelected(int col, int row) const
{
    if (!isInBounds(col, row)) {
        return false;
    }
    return _selected[static_cast<std::size_t>(toFlatIndex(col, row))];
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (!isInBounds(col, row)) {
        return;
    }
    _selected[static_cast<std::size_t>(toFlatIndex(col, row))] = selected;
}

bool GridModel::toggleSelected(int col, int row)
{
    if (!isInBounds(col, row)) {
        return false;
    }
    const std::size_t idx = static_cast<std::size_t>(toFlatIndex(col, row));
    _selected[idx] = !_selected[idx];
    return _selected[idx];
}

void GridModel::clearSelection()
{
    std::fill(_selected.begin(), _selected.end(), false);
}

std::vector<Geometry::Point2D> GridModel::getSelectedPoints() const
{
    std::vector<Geometry::Point2D> result;
    for (int row = 0; row < _rows; ++row) {
        for (int col = 0; col < _cols; ++col) {
            if (_selected[static_cast<std::size_t>(toFlatIndex(col, row))]) {
                result.push_back(Geometry::Point2D(
                    static_cast<double>(col),
                    static_cast<double>(row)));
            }
        }
    }
    return result;
}

int GridModel::getSelectedCount() const
{
    int count = 0;
    for (std::size_t i = 0; i < _selected.size(); ++i) {
        if (_selected[i]) {
            ++count;
        }
    }
    return count;
}

GridIndex GridModel::findNearestPoint(const Geometry::Point2D& gridCoord,
                                      double maxDistanceGridUnits) const
{
    // O(1) nearest integer lattice point lookup
    const int nearestCol = static_cast<int>(std::floor(gridCoord.x + 0.5));
    const int nearestRow = static_cast<int>(std::floor(gridCoord.y + 0.5));

    if (!isInBounds(nearestCol, nearestRow)) {
        return GridIndex();
    }

    const Geometry::Point2D candidate(
        static_cast<double>(nearestCol),
        static_cast<double>(nearestRow));
    const double distSq = Geometry::distanceSquared(gridCoord, candidate);
    if (distSq <= maxDistanceGridUnits * maxDistanceGridUnits) {
        return GridIndex(nearestCol, nearestRow);
    }

    return GridIndex();
}
