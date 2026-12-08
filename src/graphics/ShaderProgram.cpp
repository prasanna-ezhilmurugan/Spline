#include "ShaderProgram.hpp"

#include <GL/glew.h>
#include <filesystem>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace spline {

namespace {

std::string readShaderFile(const std::filesystem::path &path) {
  std::ifstream file(path);

  if (!file) {
    throw std::runtime_error("Unable to open shader: " + path.string());
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();

  if (file.bad() || !buffer) {
    throw std::runtime_error("Unable to read Shader: " + path.string());
  }

  return buffer.str();
}

GLuint compileShader(GLuint type, const std::string &source,
                     const std::filesystem::path &path) {
  const GLuint shader = glCreateShader(type);

  if (shader == 0) {
    throw std::runtime_error("Unable to create shader: " + path.string());
  }

  try {
    const char *sourcePtr = source.c_str();

    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    GLint success{};
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
      char infoLog[2048]{};

      glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);

      throw std::runtime_error("Shader Compilation Failed: " + path.string() +
                               "\n" + infoLog);
    }
  } catch (...) {
    glDeleteShader(shader);
    throw;
  }

  return shader;
}

} // namespace

ShaderProgram::ShaderProgram(const std::string &vertexPath,
                             const std::string &fragmentPath) {
  const auto vertexSource = readShaderFile(vertexPath);
  const auto fragmentSource = readShaderFile(fragmentPath);

  GLuint vertexShader{};
  GLuint fragmentShader{};

  try {
    vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
    fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);

    id_ = glCreateProgram();

    if (id_ == 0) {
      throw std::runtime_error("Unable to create shader Program");
    }

    glAttachShader(id_, vertexShader);
    glAttachShader(id_, fragmentShader);

    glLinkProgram(id_);

    GLint success{};
    glGetProgramiv(id_, GL_LINK_STATUS, &success);

    if (!success) {
      char infoLog[2048]{};

      glGetProgramInfoLog(id_, sizeof(infoLog), nullptr, infoLog);

      throw std::runtime_error(std::string("Shader linking failed :\n") +
                               infoLog);
    }

    glDetachShader(id_, vertexShader);
    glDetachShader(id_, fragmentShader);
  } catch (...) {
    release();

    if (vertexShader != 0) {
      glDeleteShader(vertexShader);
    }

    if (fragmentShader != 0) {
      glDeleteShader(fragmentShader);
    }

    throw;
  }

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);
}

ShaderProgram::~ShaderProgram() { release(); }

ShaderProgram::ShaderProgram(ShaderProgram &&other) noexcept
    : id_(std::exchange(other.id_, 0)),
      uniformLocations_(std::move(other.uniformLocations_)) {}

ShaderProgram &ShaderProgram::operator=(ShaderProgram &&other) noexcept {
  if (this != &other) {
    release();

    id_ = std::exchange(other.id_, 0);

    uniformLocations_ = std::move(other.uniformLocations_);
  }

  return *this;
}

void ShaderProgram::release() noexcept {
  if (id_ != 0) {
    glDeleteProgram(id_);
    id_ = 0;
  }

  uniformLocations_.clear();
}

void ShaderProgram::bind() const { glUseProgram(id_); }

GLint ShaderProgram::uniformLocation(const std::string &name) const {
  const auto it = uniformLocations_.find(name);

  if (it != uniformLocations_.end()) {
    return it->second;
  }

  const GLint location = glGetUniformLocation(id_, name.c_str());

  if (location == -1) {
    throw std::runtime_error("Shader uniform not found or inactive :" + name);
  }

  uniformLocations_.emplace(name, location);

  return location;
}

void ShaderProgram::setInt(const std::string &name, int value) const {
  glUniform1i(uniformLocation(name), value);
}

void ShaderProgram::setBool(const std::string &name, bool value) const {
  setInt(name, value ? GL_TRUE : GL_FALSE);
}

void ShaderProgram::setVec4(const std::string &name,
                            const glm::vec4 &value) const {
  glUniform4fv(uniformLocation(name), 1, glm::value_ptr(value));
}

void ShaderProgram::setMat4(const std::string &name,
                            const glm::mat4 &value) const {
  glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}
} // namespace spline