#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <exception>
#include <fstream>
#include <glm/common.hpp>
#include <glm/ext/vector_float2.hpp>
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

int main(int argc, char *argv[]) {

  // 1. Load the points from the file
  if (argc != 2) {
    std::cerr << "Usage: Spline <point-file>\n";
    return 1;
  }

  std::vector<glm::vec2> points{};
  try {
    points = loadPoints(argv[1]);
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }

  std::cout << "Loaded " << points.size() << " points" << std::endl;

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

  // 6. Render Loop
  while (!glfwWindowShouldClose(window)) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
      glfwSetWindowShouldClose(window, true);
    }

    int height{}, width{};

    glfwGetFramebufferSize(window, &width, &height);

    if (width == 0 || height == 0) {
      glfwWaitEventsTimeout(0.1);
      continue;
    }

    glViewport(0, 0, width, height);

    float aspectRatio = static_cast<float>(width) / height;

    glm::mat4 projection = createProjection(points, aspectRatio);

    glClearColor(0.07f, 0.09f, 0.13f, 1.0f);

    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);

    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE,
                       glm::value_ptr(projection));

    glBindVertexArray(VAO);

    // Draw connected Blue Lines
    glUniform4f(colorLocation, 0.35f, 0.65f, 1.0f, 1.0f);
    glDrawArrays(GL_LINE_STRIP, 0, pointCount);

    // Draw Orange Control Points
    glUniform4f(colorLocation, 1.0f, 0.65f, 0.2f, 1.0f);
    glPointSize(10.0f);
    glDrawArrays(GL_POINTS, 0, pointCount);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // 7. Release Resources
  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteProgram(shaderProgram);

  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}