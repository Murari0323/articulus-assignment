cmake_minimum_required(VERSION 3.10)
project(ArticulusCppAssignment LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(COMMON_MATH_SOURCES
    Common/GeometryUtils.cpp
    Common/CoordinateMapper.cpp
    Common/GridModel.cpp
)

set(COMMON_GUI_SOURCES
    Common/Canvas.cpp
    ${COMMON_MATH_SOURCES}
)

if(WIN32)
    set(GLUT_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/Common")
    set(GLUT_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/Common/glut32.lib" opengl32 glu32 winmm)
    add_definitions(-DGLUT_DISABLE_ATEXIT_HACK)
else()
    find_package(OpenGL REQUIRED)
    find_package(GLUT REQUIRED)
    set(GLUT_INCLUDE_DIRS ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/Common")
    set(GLUT_LIBRARIES ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})
endif()

# Problem 1: Circle Rasterization
add_executable(Problem1_CircleRasterization
    Problem1_CircleRasterization/main.cpp
    Problem1_CircleRasterization/MyCanvas.cpp
    Problem1_CircleRasterization/CircleRasterizer.cpp
    ${COMMON_GUI_SOURCES}
)
target_include_directories(Problem1_CircleRasterization PRIVATE ${GLUT_INCLUDE_DIRS})
target_link_libraries(Problem1_CircleRasterization PRIVATE ${GLUT_LIBRARIES})

# Problem 2: Best-Fit Circle
add_executable(Problem2_BestFitCircle
    Problem2_BestFitCircle/main.cpp
    Problem2_BestFitCircle/MyCanvas.cpp
    Problem2_BestFitCircle/CircleFitter.cpp
    ${COMMON_GUI_SOURCES}
)
target_include_directories(Problem2_BestFitCircle PRIVATE ${GLUT_INCLUDE_DIRS})
target_link_libraries(Problem2_BestFitCircle PRIVATE ${GLUT_LIBRARIES})

# Extra Credit: Best-Fit Ellipse
add_executable(ExtraCredit_BestFitEllipse
    ExtraCredit_BestFitEllipse/main.cpp
    ExtraCredit_BestFitEllipse/MyCanvas.cpp
    ExtraCredit_BestFitEllipse/EllipseFitter.cpp
    ${COMMON_GUI_SOURCES}
)
target_include_directories(ExtraCredit_BestFitEllipse PRIVATE ${GLUT_INCLUDE_DIRS})
target_link_libraries(ExtraCredit_BestFitEllipse PRIVATE ${GLUT_LIBRARIES})

# Standalone Unit Tests (no OpenGL/GLUT required)
add_executable(ArticulusUnitTests
    Tests/unit_tests.cpp
    Problem1_CircleRasterization/CircleRasterizer.cpp
    Problem2_BestFitCircle/CircleFitter.cpp
    ExtraCredit_BestFitEllipse/EllipseFitter.cpp
    ${COMMON_MATH_SOURCES}
)
target_include_directories(ArticulusUnitTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Common")
