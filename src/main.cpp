#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <exception>
#include <fstream>
#include <glm/common.hpp>
#include <glm/detail/qualifier.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

glm::mat4 createProjection(const std::vector<glm::vec2> &points,
                           float aspectRatio) {
  glm::vec2 minimum = points.front();
  glm::vec2 maximum = points.front();

  for (const auto &it : points) {
    minimum = glm::min(minimum, it);
    maximum = glm::max(maximum, it);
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

std::vector<glm::vec2> loadPoints(const std::string &filename) {
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open file: " + filename);
  }

  std::vector<glm::vec2> points;

  std::string line;
  int lineNumber{};

  while (std::getline(file, line)) {
    lineNumber++;

    // Ignoring empty lines and whitespace-only lines
    if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
      continue;
    }

    std::istringstream stream(line);

    float x, y;
    char comma;

    if (!(stream >> x >> comma >> y) || comma != ',' || !std::isfinite(x) ||
        !std::isfinite(y)) {
      throw std::runtime_error("Invalid point at line: " +
                               std::to_string(lineNumber));
    }

    stream >> std::ws;

    if (!stream.eof()) {
      throw std::runtime_error("Unexpected data at line: " +
                               std::to_string(lineNumber));
    }
    points.emplace_back(x, y);
  }

  if (points.size() < 2) {
    throw std::runtime_error("At least 2 points are required");
  }
  return points;
}
const char *vertexShaderSource = R"(
    #version 330 core

    layout (location = 0) in vec2 aPos;

    uniform mat4 uProjection;

    void main()
    {
        gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core

    uniform vec4 uColor;

    out vec4 FragColor;

    void main()
    {
        FragColor = uColor;
    }
)";

unsigned int compileShader(GLenum type, const char *source) {
  unsigned int shader = glCreateShader(type);

  glShaderSource(shader, 1, &source, nullptr);

  glCompileShader(shader);

  int success;
  char infoLog[1024];

  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

  if (!success) {
    glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);

    std::cerr << "Shader Compilation failed: \n" << infoLog << "\n";
    return 0;
  }

  return shader;
}

unsigned int createShaderProgram() {
  unsigned int vertexShader =
      compileShader(GL_VERTEX_SHADER, vertexShaderSource);

  unsigned int fragmentShader =
      compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

  if (!vertexShader || !fragmentShader) {
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return 0;
  }

  unsigned int program = glCreateProgram();

  glAttachShader(program, vertexShader);
  glAttachShader(program, fragmentShader);

  glLinkProgram(program);

  int success;
  char infoLog[1024];

  glGetProgramiv(program, GL_LINK_STATUS, &success);

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  if (!success) {
    glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);

    std::cerr << "Failed to link Shaders : \n" << infoLog << "\n";

    glDeleteProgram(program);
    return 0;
  }

  return program;
}

glm::vec2 catmullRom(const glm::vec2 &p0, const glm::vec2 &p1,
                     const glm::vec2 &p2, const glm::vec2 &p3, float t) {
  float t2 = t * t;
  float t3 = t * t2;

  return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                 (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                 (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

glm::vec2 catmullRomDerivative(const glm::vec2 &p0, const glm::vec2 &p1,
                               const glm::vec2 &p2, const glm::vec2 &p3,
                               float t) {
  float t2 = t * t;

  return 0.5f *
         ((-p0 + p2) + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * 2.0f * t +
          (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * 3.0f * t2);
}

std::vector<glm::vec2> generateSpline(const std::vector<glm::vec2> &points,
                                      int samplePerSegment,
                                      std::vector<glm::vec2> &derivatives) {
  if (points.size() < 2) {
    throw std::runtime_error("At Least 2 points required");
  }

  if (samplePerSegment < 1) {
    throw std::runtime_error("Invalid Spline resolution");
  }

  size_t count = (points.size() - 1) * samplePerSegment + 1;

  std::vector<glm::vec2> spline{};
  spline.reserve(count);

  derivatives.clear();
  derivatives.reserve(count);

  for (size_t i{}; i + 1 < points.size(); i++) {
    glm::vec2 p1 = points[i];
    glm::vec2 p2 = points[i + 1];

    glm::vec2 p0 = (i == 0) ? 2.0f * p1 - p2 : points[i - 1];
    glm::vec2 p3 = (i + 2 < points.size()) ? points[i + 2] : 2.0f * p2 - p1;

    for (size_t j{}; j < samplePerSegment; j++) {
      float t = static_cast<float>(j) / samplePerSegment;

      glm::vec2 position = catmullRom(p0, p1, p2, p3, t);
      glm::vec2 derivative = catmullRomDerivative(p0, p1, p2, p3, t);
      spline.push_back(position);
      derivatives.push_back(derivative);
    }
    // Include the endpoint exactly once
    if (i + 2 == points.size()) {
      spline.push_back(p2);

      derivatives.push_back(catmullRomDerivative(p0, p1, p2, p3, 1.0f));
    }
  }

  return spline;
}

struct MeshData {
  std::vector<glm::vec2> vertices;
  std::vector<unsigned int> indices;
};

MeshData generateMesh(std::vector<glm::vec2> spline,
                      std::vector<glm::vec2> derivatives, float width) {
  if (spline.size() < 2) {
    throw std::runtime_error("Not enough Spline samples");
  }

  if (spline.size() != derivatives.size()) {
    throw std::runtime_error("Spline and Derivatives count does not match");
  }

  if (!std::isfinite(width) || width <= 0.0f) {
    throw std::runtime_error("width must be positive and finite");
  }

  MeshData mesh;
  mesh.vertices.reserve(spline.size() * 2);
  mesh.indices.reserve((spline.size() - 1) * 6);

  float halfWidth = width / 2.0f;

  for (size_t i{}; i < spline.size(); i++) {
    glm::vec2 position = spline[i];
    glm::vec2 derivative = derivatives[i];

    float length = glm::length(derivative);

    if (!std::isfinite(length) || length < 0.000001f) {
      throw std::runtime_error("Degenerate tangent at sample: " +
                               std::to_string(i));
    }

    glm::vec2 tangent = glm::normalize(derivative);

    glm::vec2 normal(-tangent.y, tangent.x);

    glm::vec2 left = position + normal * halfWidth;
    glm::vec2 right = position - normal * halfWidth;

    mesh.vertices.push_back(left);
    mesh.vertices.push_back(right);
  }

  // Generate Triangle Indices
  for (size_t i{}; i + 1 < spline.size(); i++) {
    unsigned int base = static_cast<unsigned int>(2 * i);

    // First triangle
    mesh.indices.push_back(base);
    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 2);

    mesh.indices.push_back(base + 1);
    mesh.indices.push_back(base + 3);
    mesh.indices.push_back(base + 2);
  }

  return mesh;
}

int main(int argc, char *argv[]) {

  // 1. Load the points from the file
  if (argc != 3) {
    std::cerr << "Usage: Spline <point-file> <width>\n";
    return 1;
  }

  std::vector<glm::vec2> points{};
  try {
    points = loadPoints(argv[1]);
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }

  float geometricWidth;
  try {
    size_t parsed = 0;

    geometricWidth = std::stof(argv[2], &parsed);

    if (parsed != std::string(argv[2]).size() ||
        !std::isfinite(geometricWidth) || geometricWidth <= 0.0f) {
      throw std::runtime_error("width must be positive and finite");
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
  }

  const int samplePerSegment = 32;
  std::vector<glm::vec2> derivatives{};
  std::vector<glm::vec2> spline{
      generateSpline(points, samplePerSegment, derivatives)};

  MeshData mesh;
  try {
    mesh = generateMesh(spline, derivatives, geometricWidth);
  } catch (const std::exception &e) {
    std::cerr << "Mesh generation failed" << e.what() << std::endl;
    return 1;
  }

  std::cout << "Control Points: " << points.size() << std::endl;
  std::cout << "Spline Vertices: " << spline.size() << std::endl;
  std::cout << "Geometric Width: " << geometricWidth << std::endl;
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

  // 3. Create Shader Program
  unsigned int shaderProgram = createShaderProgram();

  if (!shaderProgram) {
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  GLint projectionLocation = glGetUniformLocation(shaderProgram, "uProjection");
  GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");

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

  for (const auto &vertex : spline) {
    splineVertices.push_back(vertex.x);
    splineVertices.push_back(vertex.y);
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
  meshVertices.reserve(mesh.vertices.size() * 2);

  for (const auto &vertex : mesh.vertices) {
    meshVertices.push_back(vertex.x);
    meshVertices.push_back(vertex.y);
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
               mesh.indices.size() * sizeof(unsigned int), mesh.indices.data(),
               GL_STATIC_DRAW);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, nullptr);

  glEnableVertexAttribArray(0);

  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);

  GLsizei meshIndexCount = static_cast<GLsizei>(mesh.indices.size());

  bool wireframe = false;
  // 6. Render Loop
  while (!glfwWindowShouldClose(window)) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
      glfwSetWindowShouldClose(window, true);
    }

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
      wireframe = true;
    }

    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS) {
      wireframe = false;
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

    glUseProgram(shaderProgram);

    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE,
                       glm::value_ptr(projection));

    // extruted mesh
    glBindVertexArray(meshVAO);
    glUniform4f(colorLocation, 0.25f, 0.55f, 0.85f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    glDrawElements(GL_TRIANGLES, meshIndexCount, GL_UNSIGNED_INT, nullptr);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Draw original control polygon
    glBindVertexArray(VAO);
    glUniform4f(colorLocation, 0.35f, 0.40f, 0.48f, 1.0f);
    glDrawArrays(GL_LINE_STRIP, 0, pointCount);

    // Draw Smooth Catmull-Rom Spline
    glBindVertexArray(splineVAO);
    glUniform4f(colorLocation, 0.30f, 0.75f, 1.0f, 1.0f);
    glDrawArrays(GL_LINE_STRIP, 0, splineCount);

    // Draw Orange Control Points
    glBindVertexArray(VAO);
    glUniform4f(colorLocation, 1.0f, 0.65f, 0.2f, 1.0f);
    glPointSize(10.0f);
    glDrawArrays(GL_POINTS, 0, pointCount);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // 7. Release Resources
  glDeleteVertexArrays(1, &meshVAO);
  glDeleteBuffers(1, &meshVBO);
  glDeleteBuffers(1, &meshEBO);

  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);

  glDeleteVertexArrays(1, &splineVAO);
  glDeleteBuffers(1, &splineVBO);

  glDeleteProgram(shaderProgram);

  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}