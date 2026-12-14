#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::THICK_CIRCLE_WIDTH = 3.0f;
const GLfloat MyCanvas::THIN_CIRCLE_WIDTH  = 1.3f;
const double MyCanvas::MIN_DRAG_RADIUS_GRID = 1e-3;

MyCanvas::MyCanvas()
    : _grid(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _mapper(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE, 400, 400)
    , _isDragging(false)
    , _previewCircle()
    , _result()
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

void MyCanvas::resetState()
{
    _grid.clearSelection();
    _isDragging = false;
    _previewCircle = Geometry::Circle2D();
    _result = CircleRasterizationResult();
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

void MyCanvas::renderPreviewCircle()
{
    if (!_isDragging || _previewCircle.radius <= MIN_DRAG_RADIUS_GRID) {
        return;
    }

    const Geometry::Point2D centerPx = _mapper.gridToCanvas(_previewCircle.center);
    const double radiusPx = _mapper.gridLengthToCanvas(_previewCircle.radius);

    drawCircleF(static_cast<GLfloat>(centerPx.x),
                static_cast<GLfloat>(centerPx.y),
                static_cast<GLfloat>(radiusPx),
                Geometry::COLOR_PREVIEW_CIRCLE.r,
                Geometry::COLOR_PREVIEW_CIRCLE.g,
                Geometry::COLOR_PREVIEW_CIRCLE.b,
                THIN_CIRCLE_WIDTH);
}

void MyCanvas::renderRasterizedCircles()
{
    if (!_result.valid) {
        return;
    }

    const Geometry::Point2D centerPx = _mapper.gridToCanvas(_result.originalCircle.center);
    const double origRadiusPx = _mapper.gridLengthToCanvas(_result.originalCircle.radius);

    // Draw inner and outer bounding circles (thin red)
    if (_result.innerCircle.radius > Geometry::EPSILON) {
        const double innerRadiusPx = _mapper.gridLengthToCanvas(_result.innerCircle.radius);
        drawCircleF(static_cast<GLfloat>(centerPx.x),
                    static_cast<GLfloat>(centerPx.y),
                    static_cast<GLfloat>(innerRadiusPx),
                    Geometry::COLOR_BOUND_CIRCLE_RED.r,
                    Geometry::COLOR_BOUND_CIRCLE_RED.g,
                    Geometry::COLOR_BOUND_CIRCLE_RED.b,
                    THIN_CIRCLE_WIDTH);
    }

    if (_result.outerCircle.radius > Geometry::EPSILON) {
        const double outerRadiusPx = _mapper.gridLengthToCanvas(_result.outerCircle.radius);
        drawCircleF(static_cast<GLfloat>(centerPx.x),
                    static_cast<GLfloat>(centerPx.y),
                    static_cast<GLfloat>(outerRadiusPx),
                    Geometry::COLOR_BOUND_CIRCLE_RED.r,
                    Geometry::COLOR_BOUND_CIRCLE_RED.g,
                    Geometry::COLOR_BOUND_CIRCLE_RED.b,
                    THIN_CIRCLE_WIDTH);
    }

    // Draw original user-specified circle (thick blue)
    drawCircleF(static_cast<GLfloat>(centerPx.x),
                static_cast<GLfloat>(centerPx.y),
                static_cast<GLfloat>(origRadiusPx),
                Geometry::COLOR_ORIGINAL_CIRCLE.r,
                Geometry::COLOR_ORIGINAL_CIRCLE.g,
                Geometry::COLOR_ORIGINAL_CIRCLE.b,
                THICK_CIRCLE_WIDTH);
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    if (_isDragging) {
        renderPreviewCircle();
    } else {
        renderRasterizedCircles();
    }
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    const Geometry::Point2D gridPos = _mapper.canvasToGrid(
        Geometry::Point2D(static_cast<double>(x), static_cast<double>(y)));

    if (state == GLUT_DOWN) {
        // Reset previous result and start a new circle at the exact (un-snapped) center
        resetState();
        _isDragging = true;
        _previewCircle.center = gridPos;
        _previewCircle.radius = 0.0;
    } else if (state == GLUT_UP && _isDragging) {
        _previewCircle.radius = Geometry::distance(_previewCircle.center, gridPos);
        _isDragging = false;

        if (_previewCircle.radius > MIN_DRAG_RADIUS_GRID) {
            _result = CircleRasterizer::rasterize(
                _previewCircle, _grid.getCols(), _grid.getRows());

            for (std::size_t i = 0; i < _result.selectedPoints.size(); ++i) {
                _grid.setSelected(_result.selectedPoints[i].col,
                                  _result.selectedPoints[i].row,
                                  true);
            }

            std::cout << std::fixed << std::setprecision(3)
                      << "[Problem 1] Center(grid)=(" << _result.originalCircle.center.x
                      << ", " << _result.originalCircle.center.y << ")"
                      << ", r=" << _result.originalCircle.radius
                      << ", highlighted=" << _result.selectedPoints.size()
                      << ", r_inner=" << _result.innerCircle.radius
                      << ", r_outer=" << _result.outerCircle.radius
                      << std::endl;
        }
    }

    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    const Geometry::Point2D gridPos = _mapper.canvasToGrid(
        Geometry::Point2D(static_cast<double>(x), static_cast<double>(y)));
    _previewCircle.radius = Geometry::distance(_previewCircle.center, gridPos);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 27: // ESC
        std::exit(0);
        break;
    case 'c':
    case 'C':
        resetState();
        refresh();
        break;
    default:
        break;
    }
}
