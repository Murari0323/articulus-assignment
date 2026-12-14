#ifndef MyCanvas_h
#define MyCanvas_h

#include "../Common/Canvas.h"
#include "../Common/CoordinateMapper.h"
#include "../Common/GridModel.h"
#include "CircleRasterizer.h"

//! Problem 1 interactive canvas: Circle Rasterization on a 20x20 grid.
//! Left-click and drag to define a circle; on release, the circle is rasterized
//! onto the nearest-neighbor grid points and rendered with thick blue (original)
//! and thin red (inner and outer bounding) circles.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void resetState();
    void renderGrid();
    void renderPreviewCircle();
    void renderRasterizedCircles();

    static const GLfloat THICK_CIRCLE_WIDTH;
    static const GLfloat THIN_CIRCLE_WIDTH;
    static const double MIN_DRAG_RADIUS_GRID;

    GridModel _grid;
    CoordinateMapper _mapper;
    bool _isDragging;
    Geometry::Circle2D _previewCircle;
    CircleRasterizationResult _result;
};

#endif // MyCanvas_h
