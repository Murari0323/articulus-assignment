#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;
const GLfloat Canvas::DEFAULT_POINT_SIZE = 10.0f;
const GLfloat Canvas::DEFAULT_LINE_WIDTH = 1.3f;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPointF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue);
}

void Canvas::drawPointF(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy),
                static_cast<GLfloat>(radius), red, green, blue, DEFAULT_LINE_WIDTH);
}

void Canvas::drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius,
                         GLubyte red, GLubyte green, GLubyte blue,
                         GLfloat lineWidth)
{
    if (radius <= 0.0f) {
        return;
    }

    static const int numSlices = 144;
    static const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    static const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);

    const GLfloat glY = static_cast<GLfloat>(_height) - cy;

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle),
                   glY + 0.5f + radius * std::sin(angle));
    }
    glEnd();
    glLineWidth(DEFAULT_LINE_WIDTH);
}

void Canvas::drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiAxisX, GLfloat semiAxisY,
                          GLfloat angleRadians,
                          GLubyte red, GLubyte green, GLubyte blue,
                          GLfloat lineWidth)
{
    if (semiAxisX <= 0.0f || semiAxisY <= 0.0f) {
        return;
    }

    static const int numSlices = 180;
    static const GLfloat twoPi = 2.0f * std::atan2(0.0f, -1.0f);
    static const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);

    const GLfloat cosTheta = std::cos(angleRadians);
    const GLfloat sinTheta = std::sin(angleRadians);
    const GLfloat glCenterY = static_cast<GLfloat>(_height) - cy;

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const GLfloat localX = semiAxisX * std::cos(t);
        const GLfloat localY = semiAxisY * std::sin(t);
        // Rotate in canvas coordinates (X-right, Y-down), then flip Y for OpenGL.
        const GLfloat dx = localX * cosTheta - localY * sinTheta;
        const GLfloat dy = localX * sinTheta + localY * cosTheta;
        glVertex2f(cx + 0.5f + dx, glCenterY + 0.5f - dy);
    }
    glEnd();
    glLineWidth(DEFAULT_LINE_WIDTH);
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

static void DisplayFunc()
{
    Canvas::GetInstance().display();
}

static void ReshapeFunc(int width, int height)
{
    if (width > 0 && height > 0) {
        Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
    }
}

static void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

static void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

static void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(DEFAULT_POINT_SIZE);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(DEFAULT_LINE_WIDTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
