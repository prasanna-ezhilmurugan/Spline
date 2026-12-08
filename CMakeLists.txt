cmake_minimum_required(VERSION 3.16)

project(Spline LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

add_executable(Spline src/main.cpp)

target_link_libraries(Spline PRIVATE
  OpenGL::GL 
  glfw
  GLEW::GLEW
)

target_include_directories(Spline PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_sources(Spline PRIVATE
    src/geometry/CatmullRomSpline.cpp
    src/geometry/RibbonMesh.cpp
    src/io/PointFileReader.cpp
    src/app/Settings.cpp
    src/graphics/ShaderProgram.cpp
    src/graphics/Texture2D.cpp
)