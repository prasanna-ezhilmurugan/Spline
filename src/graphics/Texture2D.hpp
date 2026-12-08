#pragma once

#include <GL/glew.h>
#include <filesystem>

namespace spline {

class Texture2D {
public:
  explicit Texture2D(const std::filesystem::path &path);

  ~Texture2D();

  Texture2D(const Texture2D &) = delete;
  Texture2D &operator=(const Texture2D &) = delete;

  Texture2D(Texture2D &&other) noexcept;
  Texture2D &operator=(Texture2D &&other) noexcept;

  void bind(const unsigned int unit = 0) const;

  [[nodiscard]]
  int width() const noexcept;

  [[nodiscard]]
  int height() const noexcept;

  [[nodiscard]]
  float aspectRatio() const noexcept;

private:
  GLuint id_{0};

  int width_{};
  int height_{};

  void release() noexcept;
};

} // namespace spline