#pragma once

#include <string>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <unordered_map>

namespace spline {

class ShaderProgram {
public:
  ShaderProgram(const std::string &vertexPath, const std::string &fragmentPath);

  ~ShaderProgram();

  // Shader program has exactly one owner

  ShaderProgram(const ShaderProgram &) = delete;
  ShaderProgram &operator=(const ShaderProgram &) = delete;

  ShaderProgram(ShaderProgram &&other) noexcept;
  ShaderProgram &operator=(ShaderProgram &&other) noexcept;

  void bind() const;

  void setInt(const std::string &name, int value) const;

  void setBool(const std::string &name, bool value) const;

  void setVec4(const std::string &name, const glm::vec4 &value) const;

  void setMat4(const std::string &name, const glm::mat4 &value) const;

private:
  GLuint id_{0};

  mutable std::unordered_map<std::string, GLint> uniformLocations_;

  [[nodiscard]]
  GLint uniformLocation(const std::string &name) const;

  void release() noexcept;
};

} // namespace spline
