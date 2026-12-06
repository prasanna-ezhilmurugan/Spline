#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>

const char *vertexShaderSource = R"(
    #version 330 core

    layout (location = 0) in vec3 aPos;

    void main()
    {
        gl_Position = vec4(aPos, 1.0);
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core

    out vec4 FragColor;

    void main()
    {
        FragColor = vec4(1.0, 0.5, 0.2, 1.0);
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

int main() {
  // 1. Initializing GLFW
  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFW\n";
    return 1;
  }

  // 2. Requesting Modern OpenGL
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  // 3. Creating a window
  GLFWwindow *window = glfwCreateWindow(1280, 800, "spline", nullptr, nullptr);

  if (!window) {
    std::cerr << "Failed to create window \n";
    glfwTerminate();
    return 1;
  }

  // 4. Activate the openGL Context
  glfwMakeContextCurrent(window);

  // 5. Initialize GLEW
  glewExperimental = GL_TRUE;

  GLenum result{glewInit()};

  if (result != GLEW_OK) {
    std::cerr << "Failed to Initialize GLEW : " << glewGetErrorString(result)
              << "\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  // 6. Configuring View Port
  int height, width;
  glfwGetFramebufferSize(window, &width, &height);
  glViewport(0, 0, width, height);

  glfwSetFramebufferSizeCallback(window,
                                 [](GLFWwindow *, int width, int height) {
                                   glViewport(0, 0, width, height);
                                 });

  // Enable Vertical synchronization
  glfwSwapInterval(1);

  unsigned int shaderProgram = createShaderProgram();

  if (!shaderProgram) {
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  // clang-format off
  float vertices[] = {
    -0.5f, -0.5f, 0.0f, // Vertex 0
    0.5f, -0.5f, 0.0f, // Vertex 1
    0.5f,  0.5f, 0.0f, // Vertex 2
    -0.5f,  0.5f, 0.0f  // Vertex 3
  };

  unsigned int indices[] = {
      0, 1, 2, // First triangle
      0, 2, 3  // Second triangle
  };
  // clang-format on

  unsigned int VBO, VAO, EBO;

  // Generate Objects
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  // Bind VAO
  glBindVertexArray(VAO);
  // Bind and Populate VBO
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);

  glEnableVertexAttribArray(0);

  // unbind
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  //  7. Render the Main Loop
  while (!glfwWindowShouldClose(window)) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
      glfwSetWindowShouldClose(window, true);
    }

    // Clear Previous Frame
    glClearColor(0.07f, 0.09f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Activate Shaders
    glUseProgram(shaderProgram);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

    glfwSwapBuffers(window);

    glfwPollEvents();
  }

  // 8. Cleanup
  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
  glDeleteProgram(shaderProgram);
  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}