#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::FITTED_ELLIPSE_WIDTH = 2.0f;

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

void MyCanvas::renderFittedEllipse()
{
    if (!_fitResult.valid) {
        return;
    }

    const Geometry::Point2D centerPx = _mapper.gridToCanvas(_fitResult.ellipse.center);
    const double semiXPx = _mapper.gridLengthToCanvas(_fitResult.ellipse.semiAxisX);
    const double semiYPx = _mapper.gridLengthToCanvas(_fitResult.ellipse.semiAxisY);

    drawEllipseF(static_cast<GLfloat>(centerPx.x),
                 static_cast<GLfloat>(centerPx.y),
                 static_cast<GLfloat>(semiXPx),
                 static_cast<GLfloat>(semiYPx),
                 static_cast<GLfloat>(_fitResult.ellipse.angleRadians),
                 Geometry::COLOR_FITTED_SHAPE.r,
                 Geometry::COLOR_FITTED_SHAPE.g,
                 Geometry::COLOR_FITTED_SHAPE.b,
                 FITTED_ELLIPSE_WIDTH);
}

void MyCanvas::generateBestFitEllipse()
{
    const std::vector<Geometry::Point2D> selectedPts = _grid.getSelectedPoints();
    _fitResult = EllipseFitter::fit(selectedPts);

    if (_fitResult.valid) {
        const double angleDeg = _fitResult.ellipse.angleRadians * (180.0 / Geometry::PI);
        std::cout << std::fixed << std::setprecision(4)
                  << "[Extra Credit] Fitted Ellipse (n=" << selectedPts.size() << "): "
                  << "Center(grid)=(" << _fitResult.ellipse.center.x
                  << ", " << _fitResult.ellipse.center.y << ")"
                  << ", a=" << _fitResult.ellipse.semiAxisX
                  << ", b=" << _fitResult.ellipse.semiAxisY
                  << ", angle=" << angleDeg << " deg"
                  << std::endl;
    } else {
        std::cout << "[Extra Credit] Cannot fit ellipse: " << _fitResult.message << std::endl;
    }
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _fitResult = EllipseFitResult();
    std::cout << "[Extra Credit] Grid cleared." << std::endl;
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    renderFittedEllipse();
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
        generateBestFitEllipse();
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
