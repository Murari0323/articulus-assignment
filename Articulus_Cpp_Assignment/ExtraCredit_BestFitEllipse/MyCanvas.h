#ifndef MyCanvas_h
#define MyCanvas_h

#include "../Common/Canvas.h"
#include "../Common/CoordinateMapper.h"
#include "../Common/GridModel.h"
#include "EllipseFitter.h"

//! Extra Credit interactive canvas: Best-Fit Ellipse on a 20x20 grid.
//! Click grid points to toggle them between gray and blue.
//! Press 'G' to compute and display the best-fit rotated ellipse.
//! Press 'C' to reset the grid and clear the fitted ellipse.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void renderGrid();
    void renderFittedEllipse();
    void generateBestFitEllipse();
    void clearAll();

    static const GLfloat FITTED_ELLIPSE_WIDTH;

    GridModel _grid;
    CoordinateMapper _mapper;
    EllipseFitResult _fitResult;
};

#endif // MyCanvas_h
