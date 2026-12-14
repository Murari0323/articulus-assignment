#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Articulus C++ Assignment - Problem 2: Best-Fit Circle ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-Click Point : Toggle grid point (Gray <-> Blue)" << std::endl;
    std::cout << "  G                : Generate and display best-fit circle" << std::endl;
    std::cout << "  C                : Clear grid and fitted circle" << std::endl;
    std::cout << "  ESC              : Exit" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(400, 400, "Problem 2 - Best-Fit Circle");
    glutMainLoop();
    return 0;
}
