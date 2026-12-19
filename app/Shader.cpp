#include "Shader.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <format>
#include <fstream>
#include <iterator>
#include <utility>

namespace {
std::expected<std::string, std::string> read_all(const std::filesystem::path &shader_path) {
    std::ifstream file(shader_path, std::ios::binary);
    if (!file) {
        return std::unexpected(std::format("Failed to open shader file: {}", shader_path.string()));
    }

    std::string shader_source(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>{});

    if (file.bad()) {
        return std::unexpected(std::format("Failed to read shader file: {}", shader_path.string()));
    }

    return shader_source;
}

std::string get_shader_info_log(const GLuint shader) {
    GLint log_length = 0;

    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
    if (log_length <= 1) {
        return {};
    }

    std::string info_log(static_cast<std::size_t>(log_length), '\0');

    GLsizei characters_written = 0;
    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), &characters_written, info_log.data());

    info_log.resize(static_cast<std::size_t>(characters_written));

    return info_log;
}

std::string get_program_info_log(const GLuint program) {
    GLint log_length = 0;

    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
    if (log_length <= 1) {
        return {};
    }

    std::string info_log(static_cast<std::size_t>(log_length), '\0');

    GLsizei characters_written = 0;
    glGetProgramInfoLog(program, static_cast<GLsizei>(info_log.size()), &characters_written, info_log.data());

    info_log.resize(static_cast<std::size_t>(characters_written));

    return info_log;
}

constexpr std::string_view shader_type_to_string(const GLenum type) noexcept {
    switch (type) {
        case GL_VERTEX_SHADER: return "vertex";
        case GL_FRAGMENT_SHADER: return "fragment";
        default: return "unknown";
    }
}

std::expected<GLuint, std::string> compile_shader(const GLenum shader_type,
                                                  const std::string_view shader_source,
                                                  const std::filesystem::path &shader_path) {

    const std::string_view shader_type_str = shader_type_to_string(shader_type);

    if (shader_source.empty()) {
        return std::unexpected(std::format("Empty source for {} shader: {}", std::string(shader_type_str), shader_path.string()));
    }

    const GLuint shader_id = glCreateShader(shader_type);
    if (shader_id == 0) {
        return std::unexpected(std::format("Failed to create {} shader object.", std::string(shader_type_str)));
    }

    const GLchar *source_ptr = shader_source.data();
    const auto source_length = static_cast<GLint>(shader_source.size());

    glShaderSource(shader_id, 1, &source_ptr, &source_length);
    glCompileShader(shader_id);

    GLint success = GL_FALSE;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &success);

    if (success != GL_TRUE) {
        std::string error_message = std::format("Failed to compile {} shader: {}\n{}", shader_type_str, shader_path.string(), get_shader_info_log(shader_id));

        glDeleteShader(shader_id);

        return std::unexpected(std::move(error_message));
    }

    return shader_id;
}

std::expected<GLuint, std::string> create_shader_program(const std::string_view vertex_shader_source, const std::filesystem::path &vertex_shader_path,
                                                         const std::string_view fragment_shader_source, const std::filesystem::path &fragment_shader_path) {

    auto vertex_shader_result = compile_shader(GL_VERTEX_SHADER, vertex_shader_source, vertex_shader_path);
    if (!vertex_shader_result) {
        return std::unexpected(std::move(vertex_shader_result.error()));
    }

    const GLuint vertex_shader_id = *vertex_shader_result;

    auto fragment_shader_result = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source, fragment_shader_path);
    if (!fragment_shader_result) {
        glDeleteShader(vertex_shader_id);
        return std::unexpected(std::move(fragment_shader_result.error()));
    }

    const GLuint fragment_shader_id = *fragment_shader_result;

    const GLuint program_id = glCreateProgram();

    if (program_id == 0) {
        glDeleteShader(vertex_shader_id);
        glDeleteShader(fragment_shader_id);

        return std::unexpected("Failed to create OpenGL shader program.");
    }

    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);

    glLinkProgram(program_id);

    GLint success = GL_FALSE;

    glGetProgramiv(program_id, GL_LINK_STATUS, &success);

    glDetachShader(program_id, vertex_shader_id);
    glDetachShader(program_id, fragment_shader_id);

    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    if (success != GL_TRUE) {
        std::string error = std::format("Failed to link shader program.\n{}", get_program_info_log(program_id));

        glDeleteProgram(program_id);

        return std::unexpected(std::move(error));
    }

    return program_id;
}
}

std::expected<Shader, std::string> Shader::from_files(const std::filesystem::path &vertex_shader_path, const std::filesystem::path &fragment_shader_path) {
    auto vs_source_result = read_all(vertex_shader_path);
    if (!vs_source_result) {
        return std::unexpected(std::move(vs_source_result.error()));
    }

    auto fs_source_result = read_all(fragment_shader_path);
    if (!fs_source_result) {
        return std::unexpected(std::move(fs_source_result.error()));
    }

    auto shader_program_result = create_shader_program(*vs_source_result, vertex_shader_path,
                                                       *fs_source_result, fragment_shader_path);
    if (!shader_program_result) {
        return std::unexpected(std::move(shader_program_result.error()));
    }

    return Shader(*shader_program_result);
}

Shader::Shader(Shader &&other) noexcept
    : m_id(std::exchange(other.m_id, 0))
    , m_uniforms_cache(std::move(other.m_uniforms_cache)) {}

Shader &Shader::operator=(Shader &&other) noexcept {
    if (this != &other) {
        if (m_id != 0) {
            glDeleteProgram(m_id);
        }

        m_id = std::exchange(other.m_id, 0);
        m_uniforms_cache = std::move(other.m_uniforms_cache);
    }

    return *this;
}

Shader::~Shader() {
    if (m_id != 0) {
        glDeleteProgram(m_id);
    }
}

void Shader::use() const noexcept {
    glUseProgram(m_id);
}

GLuint Shader::id() const noexcept {
    return m_id;
}

void Shader::set_int(const std::string_view name, const int value) {
    glUniform1i(uniform_location(name), value);
}

void Shader::set_mat4(const std::string_view name, const glm::mat4 &matrix) {
    glUniformMatrix4fv(uniform_location(name), 1, GL_FALSE, glm::value_ptr(matrix));
}

GLint Shader::uniform_location(const std::string_view uniform_name) {
    if (m_id == 0) {
        return -1;
    }

    std::string key(uniform_name);

    if (const auto it = m_uniforms_cache.find(key); it != m_uniforms_cache.end()) {
        return it->second;
    }

    const GLint location = glGetUniformLocation(m_id, key.c_str());
    m_uniforms_cache.emplace(std::move(key), location);

    return location;
}
