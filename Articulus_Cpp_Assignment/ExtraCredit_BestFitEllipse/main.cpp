#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Articulus C++ Assignment - Extra Credit: Best-Fit Ellipse ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-Click Point : Toggle grid point (Gray <-> Blue)" << std::endl;
    std::cout << "  G                : Generate and display best-fit ellipse" << std::endl;
    std::cout << "  C                : Clear grid and fitted ellipse" << std::endl;
    std::cout << "  ESC              : Exit" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(400, 400, "Extra Credit - Best-Fit Ellipse");
    glutMainLoop();
    return 0;
}
