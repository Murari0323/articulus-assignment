#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::FITTED_CIRCLE_WIDTH = 2.0f;

MyCanvas::MyCanvas()
    : _grid(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _mapper(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE, 400, 400)
    , _fitResult()
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.updateCanvasSize(static_cast<int>(width), static_cast<int>(height));
}

void MyCanvas::renderGrid()
{
    const int rows = _grid.getRows();
    const int cols = _grid.getCols();

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const Geometry::Point2D canvasPt = _mapper.gridToCanvas(
                Geometry::Point2D(static_cast<double>(col), static_cast<double>(row)));
            const Geometry::ColorRGB color = _grid.isSelected(col, row)
                ? Geometry::COLOR_SELECTED_BLUE
                : Geometry::COLOR_GRID_GRAY;
            drawPointF(static_cast<GLfloat>(canvasPt.x),
                       static_cast<GLfloat>(canvasPt.y),
                       color.r, color.g, color.b);
        }
    }
}

void MyCanvas::renderFittedCircle()
{
    if (!_fitResult.valid) {
        return;
    }

    const Geometry::Point2D centerPx = _mapper.gridToCanvas(_fitResult.circle.center);
    const double radiusPx = _mapper.gridLengthToCanvas(_fitResult.circle.radius);

    drawCircleF(static_cast<GLfloat>(centerPx.x),
                static_cast<GLfloat>(centerPx.y),
                static_cast<GLfloat>(radiusPx),
                Geometry::COLOR_FITTED_SHAPE.r,
                Geometry::COLOR_FITTED_SHAPE.g,
                Geometry::COLOR_FITTED_SHAPE.b,
                FITTED_CIRCLE_WIDTH);
}

void MyCanvas::generateBestFitCircle()
{
    const std::vector<Geometry::Point2D> selectedPts = _grid.getSelectedPoints();
    _fitResult = CircleFitter::fit(selectedPts);

    if (_fitResult.valid) {
        std::cout << std::fixed << std::setprecision(4)
                  << "[Problem 2] Fitted Circle (n=" << selectedPts.size() << "): "
                  << "Center(grid)=(" << _fitResult.circle.center.x
                  << ", " << _fitResult.circle.center.y << ")"
                  << ", r=" << _fitResult.circle.radius
                  << ", RMS error=" << _fitResult.rmsError
                  << std::endl;
    } else {
        std::cout << "[Problem 2] Cannot fit circle: " << _fitResult.message << std::endl;
    }
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _fitResult = CircleFitResult();
    std::cout << "[Problem 2] Grid cleared." << std::endl;
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    renderFittedCircle();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const Geometry::Point2D gridPos = _mapper.canvasToGrid(
        Geometry::Point2D(static_cast<double>(x), static_cast<double>(y)));
    const GridIndex hit = _grid.findNearestPoint(gridPos);

    if (hit.isValid()) {
        _grid.toggleSelected(hit.col, hit.row);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        generateBestFitCircle();
        refresh();
        break;
    case 'c':
    case 'C':
        clearAll();
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
