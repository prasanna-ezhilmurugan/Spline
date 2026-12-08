#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <exception>
#include <glm/common.hpp>
#include <glm/detail/qualifier.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

#include "app/Settings.hpp"

#include "geometry/CatmullRomSpline.hpp"
#include "geometry/GeometryTypes.hpp"
#include "geometry/RibbonMesh.hpp"

#include "io/PointFileReader.hpp"

#include "graphics/ShaderProgram.hpp"
#include "graphics/Texture2D.hpp"

glm::mat4 createProjection(const std::vector<spline::Vertex> &vertices,
                           float aspectRatio) {
  glm::vec2 minimum = vertices.front().postion;
  glm::vec2 maximum = vertices.front().postion;

  for (const auto &vertex : vertices) {
    minimum = glm::min(minimum, vertex.postion);
    maximum = glm::max(maximum, vertex.postion);
  }

  glm::vec2 center = (maximum + minimum) * 0.5f;
  glm::vec2 size = maximum - minimum;

  float halfWidth = std::max(size.x * 0.5f, 0.5f);
  float halfHeight = std::max(size.y * 0.5f, 0.5f);

  // Add padding around the geometry
  halfWidth = 1.2f * halfWidth;
  halfHeight = 1.2f * halfHeight;

  // Preserve the aspect ratio
  halfHeight = std::max(halfHeight, halfHeight / aspectRatio);
  halfWidth = halfWidth * aspectRatio;

  // clang-format off
  return glm::ortho(
    center.x - halfWidth,
    center.x + halfWidth,
    center.y - halfHeight,
    center.y + halfHeight,
    -1.0f,
    1.0f
  );
  // clang-format on
}

int main(int argc, char *argv[]) {

  spline::ApplicationSettings settings;

  std::vector<glm::vec2> points;

  spline::sampledSpline spline;
  spline::MeshData mesh;

  try {
    settings = spline::parseArguements(argc, argv);

    points = spline::loadPoints(settings.pointsFile);

    const spline::CatmullRomSpline curve(points);

    spline = curve.sample(settings.geometry.subdivisions);

    mesh = spline::generateRibbonMesh(spline, settings.geometry.ribbon);

  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }

  std::cout << "Control Points: " << points.size() << std::endl;
  std::cout << "Spline Vertices: " << spline.size() << std::endl;
  std::cout << "Geometric Width: " << settings.geometry.ribbon.width
            << std::endl;
  std::cout << "Mesh Vertices: " << mesh.vertices.size() << std::endl;
  std::cout << "Mesh Triangles: " << mesh.indices.size() / 3 << std::endl;
  std::cout << "Mesh Indices: " << mesh.indices.size() << std::endl;

  // 2. Initialize GLFW and openGL
  if (!glfwInit()) {
    std::cerr << "Failed to Initialize GLFW" << std::endl;
    return 1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = glfwCreateWindow(1280, 800, "spline", nullptr, nullptr);
  if (!window) {
    std::cerr << "Failed to create GLFW Window" << std::endl;
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(window);

  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) {
    std::cerr << "Failed to initialize GLEW" << std::endl;
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }
  glfwSwapInterval(1);

  int exitCode = 0;

  try {
    spline::ShaderProgram shader("shaders/mesh.vert", "shaders/mesh.frag");

    spline::Texture2D texture(settings.textureFile);

    std::cout << "===========================" << std::endl;
    std::cout << "Texture Loaded" << std::endl;
    std::cout << "===========================" << std::endl;

    shader.bind();
    shader.setInt("uTexture", 0);

    // 4. Prepare Vertex Data
    std::vector<float> vertices{};
    vertices.reserve(points.size() * 2);

    for (const auto &point : points) {
      vertices.push_back(point.x);
      vertices.push_back(point.y);
    }

    // 5. create VAO and VBO
    unsigned int VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    GLsizei pointCount = static_cast<GLsizei>(points.size());

    std::vector<float> splineVertices{};
    splineVertices.reserve(spline.size() * 2);

    for (const auto &sample : spline) {
      splineVertices.push_back(sample.position.x);
      splineVertices.push_back(sample.position.y);
    }

    // Spline vertext and buffer
    unsigned int splineVAO, splineVBO;
    glGenVertexArrays(1, &splineVAO);
    glGenBuffers(1, &splineVBO);

    glBindVertexArray(splineVAO);

    glBindBuffer(GL_ARRAY_BUFFER, splineVBO);
    glBufferData(GL_ARRAY_BUFFER, splineVertices.size() * sizeof(float),
                 splineVertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    GLsizei splineCount = static_cast<GLsizei>(spline.size());

    // mesh vertex and buffer
    std::vector<float> meshVertices;
    meshVertices.reserve(mesh.vertices.size() * 4);

    for (const auto &vertex : mesh.vertices) {
      meshVertices.push_back(vertex.postion.x);
      meshVertices.push_back(vertex.postion.y);

      meshVertices.push_back(vertex.uv.x);
      meshVertices.push_back(vertex.uv.y);
    }

    unsigned int meshVAO, meshVBO, meshEBO;
    glGenVertexArrays(1, &meshVAO);
    glGenBuffers(1, &meshVBO);
    glGenBuffers(1, &meshEBO);

    glBindVertexArray(meshVAO);

    glBindBuffer(GL_ARRAY_BUFFER, meshVBO);
    glBufferData(GL_ARRAY_BUFFER, meshVertices.size() * sizeof(float),
                 meshVertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 mesh.indices.size() * sizeof(std::uint32_t),
                 mesh.indices.data(), GL_STATIC_DRAW);

    // Attribute 0: Position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, nullptr);
    glEnableVertexAttribArray(0);
    // Attribute 0: Texture Coordinates
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    GLsizei meshIndexCount = static_cast<GLsizei>(mesh.indices.size());

    enum class RenderMode { Textured, Wireframe, Solid };
    RenderMode renderMode = RenderMode::Textured;
    // 6. Render Loop
    while (!glfwWindowShouldClose(window)) {
      if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
      }

      if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        renderMode = RenderMode::Wireframe;
      }
      if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        renderMode = RenderMode::Solid;
      }
      if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) {
        renderMode = RenderMode::Textured;
      }

      int height{}, width{};

      glfwGetFramebufferSize(window, &width, &height);

      if (width == 0 || height == 0) {
        glfwWaitEventsTimeout(0.1);
        continue;
      }

      glViewport(0, 0, width, height);

      float aspectRatio = static_cast<float>(width) / height;

      glm::mat4 projection = createProjection(mesh.vertices, aspectRatio);

      glClearColor(0.07f, 0.09f, 0.13f, 1.0f);

      glClear(GL_COLOR_BUFFER_BIT);

      shader.bind();
      shader.setMat4("uProjection", projection);

      // extruted mesh
      glBindVertexArray(meshVAO);

      if (renderMode == RenderMode::Textured) {
        shader.setBool("uUseTexture", true);

        texture.bind(0);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
      } else {
        shader.setBool("uUseTexture", false);

        shader.setVec4("uColor", {0.25f, 0.55f, 0.85f, 1.0f});

        glPolygonMode(GL_FRONT_AND_BACK, (renderMode == RenderMode::Wireframe)
                                             ? GL_LINE
                                             : GL_FILL);
      }

      glDrawElements(GL_TRIANGLES, meshIndexCount, GL_UNSIGNED_INT, nullptr);
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

      shader.setBool("uUseTexture", false);

      // original control polygon
      glBindVertexArray(VAO);
      shader.setVec4("uColor", {0.35f, 0.40f, 0.48f, 1.0f});
      glDrawArrays(GL_LINE_STRIP, 0, pointCount);

      // Draw Smooth Catmull-Rom Spline
      glBindVertexArray(splineVAO);
      shader.setVec4("uColor", {0.30f, 0.75f, 1.0f, 1.0f});
      glDrawArrays(GL_LINE_STRIP, 0, splineCount);

      // Draw Orange Control Points
      glBindVertexArray(VAO);
      shader.setVec4("uColor", {1.0f, 0.65f, 0.2f, 1.0f});
      glPointSize(10.0f);
      glDrawArrays(GL_POINTS, 0, pointCount);

      glfwSwapBuffers(window);
      glfwPollEvents();
    }

    glDeleteVertexArrays(1, &meshVAO);
    glDeleteBuffers(1, &meshVBO);
    glDeleteBuffers(1, &meshEBO);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);

    glDeleteVertexArrays(1, &splineVAO);
    glDeleteBuffers(1, &splineVBO);

  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    exitCode = 1;
  }

  glfwDestroyWindow(window);
  glfwTerminate();

  return exitCode;
}