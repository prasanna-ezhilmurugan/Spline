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

#include "geometry/CatmullRomSpline.hpp"
#include "geometry/GeometryTypes.hpp"
#include "geometry/RibbonMesh.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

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
    layout (location = 1) in vec2 aUV;

    uniform mat4 uProjection;

    out vec2 vUV;

    void main()
    {
      gl_Position = uProjection * vec4(aPos, 0.0, 1.0);

      vUV = aUV;
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core

    in vec2 vUV;

    uniform vec4 uColor;

    uniform sampler2D uTexture;

    uniform bool uUseTexture;

    out vec4 FragColor;

    void main()
    {
      if(uUseTexture){
        FragColor = texture(uTexture, vUV);
      } 
      else {
        FragColor = uColor;
      }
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

GLuint loadTexture(const std::string &filename) {
  int width{}, height{}, channels{};
  stbi_set_flip_vertically_on_load(true);

  unsigned char *data =
      stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);

  if (!data) {
    throw std::runtime_error("Failed to load Texture: " + filename);
  }

  GLuint texture{};

  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  // Texture wrapping
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  // Texture filtering
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  // upload pixel data
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, data);

  glGenerateMipmap(GL_TEXTURE_2D);
  stbi_image_free(data);

  glBindTexture(GL_TEXTURE_2D, 0);

  std::cout << "=================================================" << std::endl;
  std::cout << "Texture Loaded : " << filename << std::endl;
  std::cout << "Resolution : " << width << "X" << height << std::endl;
  std::cout << "Original Channels : " << channels << std::endl;
  std::cout << "=================================================" << std::endl;

  return texture;
}

int main(int argc, char *argv[]) {

  // 1. Load the points from the file
  if (argc != 4) {
    std::cerr << "Usage: Spline <point-file> <texture-file> <width>\n";
    return 1;
  }

  std::vector<glm::vec2> points{};
  try {
    points = loadPoints(argv[1]);
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }

  float geometricWidth{};
  try {
    size_t parsed = 0;

    geometricWidth = std::stof(argv[3], &parsed);

    if (parsed != std::string(argv[3]).size() ||
        !std::isfinite(geometricWidth) || geometricWidth <= 0.0f) {
      throw std::runtime_error("width must be positive and finite");
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
  }

  constexpr int kDefaultSubdivision{32};

  spline::sampledSpline spline;
  spline::MeshData mesh;

  try {
    const spline::CatmullRomSpline curve(points);

    spline = curve.sample(kDefaultSubdivision);

    const spline::RibbonSettings settings{geometricWidth, 1.0f};

    mesh = spline::generateRibbonMesh(spline, settings);

  } catch (const std::exception &e) {
    std::cerr << "Geometry generation failed : " << e.what() << std::endl;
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

  GLuint texture{};
  try {
    texture = loadTexture(argv[2]);
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";

    glfwDestroyWindow(window);
    glfwTerminate();

    return 1;
  }

  // 3. Create Shader Program
  unsigned int shaderProgram = createShaderProgram();

  if (!shaderProgram) {
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  GLint projectionLocation = glGetUniformLocation(shaderProgram, "uProjection");
  GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
  GLint textureLocation = glGetUniformLocation(shaderProgram, "uTexture");
  GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");

  glUseProgram(shaderProgram);

  glUniform1i(textureLocation, 0);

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
               mesh.indices.size() * sizeof(std::uint32_t), mesh.indices.data(),
               GL_STATIC_DRAW);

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

    glUseProgram(shaderProgram);

    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE,
                       glm::value_ptr(projection));

    // extruted mesh
    glBindVertexArray(meshVAO);

    if (renderMode == RenderMode::Textured) {
      glUniform1i(useTextureLocation, GL_TRUE);
      glActiveTexture(GL_TEXTURE0);

      glBindTexture(GL_TEXTURE_2D, texture);
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    } else {
      glUniform1i(useTextureLocation, GL_FALSE);
      glUniform4f(colorLocation, 0.25f, 0.55f, 0.85f, 1.0f);
      glPolygonMode(GL_FRONT_AND_BACK,
                    (renderMode == RenderMode::Wireframe) ? GL_LINE : GL_FILL);
    }

    glDrawElements(GL_TRIANGLES, meshIndexCount, GL_UNSIGNED_INT, nullptr);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glUniform1i(useTextureLocation, GL_FALSE);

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
  glDeleteTextures(1, &texture);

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