#include "Texture2D.hpp"
#include <GLFW/glfw3.h>
#include <memory>
#include <stdexcept>
#include <utility>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace spline {

Texture2D::Texture2D(const std::filesystem::path &path) {
  int channels{};
  const std::string filename = path.string();

  stbi_set_flip_vertically_on_load(true);

  using ImageData = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;

  ImageData pixels(
      stbi_load(filename.c_str(), &width_, &height_, &channels, STBI_rgb_alpha),
      &stbi_image_free);

  if (!pixels) {
    const char *reason = stbi_failure_reason();

    throw std::runtime_error(
        "Failed to load texture: " + filename +
        "\nReason :" + (reason ? reason : "Unknown Reason"));
  }

  GLint MaxTextureSize{};
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &MaxTextureSize);

  if (width_ <= 0 || height_ <= 0 || width_ > MaxTextureSize ||
      height_ > MaxTextureSize) {
    throw std::runtime_error("Unsupported Texture dimension" + filename);
  }

  glGenTextures(1, &id_);

  if (id_ == 0) {
    throw std::runtime_error("Unable to create openGl Texture");
  }

  glBindTexture(GL_TEXTURE_2D, id_);

  // Texture wrapping
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  // Texture filtering
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width_, height_, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, pixels.get());

  glGenerateMipmap(GL_TEXTURE_2D);

  glBindTexture(GL_TEXTURE_2D, 0);
}

Texture2D::~Texture2D() { release(); }

Texture2D::Texture2D(Texture2D &&other) noexcept
    : id_(std::exchange(other.id_, 0)), width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)) {}

Texture2D &Texture2D::operator=(Texture2D &&other) noexcept {
  if (this != &other) {
    release();

    id_ = std::exchange(other.id_, 0);
    width_ = std::exchange(other.width_, 0);
    height_ = std::exchange(other.height_, 0);
  }

  return *this;
}

void Texture2D::release() noexcept {
  if (id_ != 0) {
    glDeleteTextures(1, &id_);
    id_ = 0;
  }

  width_ = 0;
  height_ = 0;
}

void Texture2D::bind(unsigned int unit) const {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, id_);
}

int Texture2D::width() const noexcept { return width_; }

int Texture2D::height() const noexcept { return height_; }

float Texture2D::aspectRatio() const noexcept {
  return height_ > 0 ? static_cast<float>(width_) / height_ : 0.0f;
}

} // namespace spline
