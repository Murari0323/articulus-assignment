#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Articulus C++ Assignment - Problem 1: Circle Rasterization ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-Click + Drag : Define circle center and radius" << std::endl;
    std::cout << "  Release Left Btn  : Rasterize circle & show original/inner/outer circles" << std::endl;
    std::cout << "  C                 : Clear grid" << std::endl;
    std::cout << "  ESC               : Exit" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(400, 400, "Problem 1 - Circle Rasterization");
    glutMainLoop();
    return 0;
}
