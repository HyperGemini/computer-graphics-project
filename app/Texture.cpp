#include "Texture.hpp"

#include <stb_image.h>

#include <format>
#include <memory>
#include <utility>


std::expected<Texture, std::string> Texture::from_file(const std::filesystem::path &texture_path, const bool flip_vertically) {
    stbi_set_flip_vertically_on_load(flip_vertically ? 1 : 0);

    int width = 0;
    int height = 0;
    int channels = 0;

    const std::string texture_path_str = texture_path.string();

    using ImageData = std::unique_ptr<unsigned char, decltype(&stbi_image_free)>;

    const ImageData image_data(stbi_load(texture_path_str.c_str(), &width, &height, &channels, 0), &stbi_image_free);
    if (!image_data) {
        const char *reason = stbi_failure_reason();
        return std::unexpected(std::format("Failed to load texture: {}\n{}", texture_path_str, reason ? reason : "Unknown error"));
    }

    if (channels != 3 && channels != 4) {
        return std::unexpected(std::format("Unsupported texture format: {} ({} channels)", texture_path_str, channels));
    }

    const GLenum format = channels == 4 ? GL_RGBA : GL_RGB;
    const GLint internal_format = channels == 4 ? GL_RGBA8 : GL_RGB8;

    GLuint texture_id = 0;
    glGenTextures(1, &texture_id);

    if (texture_id == 0) {
        return std::unexpected("Failed to generate OpenGL texture.");
    }

    glBindTexture(GL_TEXTURE_2D, texture_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, format, GL_UNSIGNED_BYTE, image_data.get());

    glGenerateMipmap(GL_TEXTURE_2D);

    return Texture(texture_id);
}

Texture::Texture(Texture &&other) noexcept
    : m_id(std::exchange(other.m_id, 0)) {}

Texture &Texture::operator=(Texture &&other) noexcept {
    if (this != &other) {
        if (m_id != 0) {
            glDeleteTextures(1, &m_id);
        }

        m_id = std::exchange(other.m_id, 0);
    }

    return *this;
}

Texture::~Texture() {
    if (m_id != 0) {
        glDeleteTextures(1, &m_id);
    }
}

void Texture::bind(const GLenum unit) const noexcept {
    glActiveTexture(unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}

GLuint Texture::id() const noexcept {
    return m_id;
}