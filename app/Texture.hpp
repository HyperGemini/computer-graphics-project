#ifndef PROJECT_TEXTURE_HPP
#define PROJECT_TEXTURE_HPP

#include <glad/glad.h>

#include <expected>
#include <filesystem>
#include <string>

class Texture {
public:
    static std::expected<Texture, std::string> from_file(const std::filesystem::path &texture_path,
                                                         bool flip_vertically = true);

    Texture(const Texture &other) = delete;
    Texture &operator=(const Texture &other) = delete;

    Texture(Texture &&other) noexcept;
    Texture &operator=(Texture &&other) noexcept;

    ~Texture();

    void bind(GLenum unit = GL_TEXTURE0) const noexcept;
    GLuint id() const noexcept;

private:
    GLuint m_id = 0;

    explicit Texture(const GLuint id) noexcept
        : m_id(id) {}
};

#endif
