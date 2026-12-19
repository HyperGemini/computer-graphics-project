#ifndef PROJECT_SHADER_HPP
#define PROJECT_SHADER_HPP

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

class Shader {
public:
    static std::expected<Shader, std::string> from_files(const std::filesystem::path &vertex_shader_path,
                                                         const std::filesystem::path &fragment_shader_path);

    Shader(const Shader &other) = delete;
    Shader &operator=(const Shader &other) = delete;

    Shader(Shader &&other) noexcept;
    Shader &operator=(Shader &&other) noexcept;

    ~Shader();

    void use() const noexcept;

    GLuint id() const noexcept;

    void set_int(std::string_view name, int value);
    void set_mat4(std::string_view name, const glm::mat4 &matrix);

private:
    GLuint m_id = 0;
    std::unordered_map<std::string, GLint> m_uniforms_cache;

    explicit Shader(const GLuint program_id) noexcept
        : m_id(program_id) {}

    GLint uniform_location(std::string_view uniform_name);
};

#endif
