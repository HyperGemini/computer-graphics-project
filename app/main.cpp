#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_image.h"

#include <array>
#include <print>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>

static void framebuffer_size_callback(GLFWwindow *window, int width, int height);

static void process_input(GLFWwindow *window);

static void mouse_callback(GLFWwindow *window, double mouse_x, double mouse_y);
static void scroll_callback(GLFWwindow *window, double scroll_x, double scroll_y);

static std::string get_shader_info_log(GLuint shader);

static std::string get_program_info_log(GLuint program);

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

glm::vec3 camera_position = glm::vec3(0.0f, 4.0f, 8.0f);
glm::vec3 camera_front = glm::normalize(glm::vec3(0.0f, 0.5f, -1.0f) - camera_position);
glm::vec3 camera_up = glm::vec3(0.0f, 1.0f, 0.0f);

float delta_time = 0.0f;
float last_frame = 0.0f;

float camera_yaw = -90.0f;
float camera_pitch = -21.0f;

bool is_first_mouse_move = true;
float last_mouse_x = static_cast<float>(WINDOW_WIDTH) / 2.0f;
float last_mouse_y = static_cast<float>(WINDOW_HEIGHT) / 2.0f;

float camera_fov = 45.0f;

const char *vertex_shader_source = R"s(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoord = aTexCoord;
}
)s";

const char *fragment_shader_source = R"s(
#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D pyramidTexture;

void main()
{
    FragColor = texture(pyramidTexture, TexCoord);
}
)s";

int main() {
    if (glfwInit() != GLFW_TRUE) {
        std::println(stderr, "Failed to initialize GLFW!");
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Pyramid", nullptr, nullptr);
    if (window == nullptr) {
        std::println(stderr, "Failed to create GLFW window!");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::println(stderr, "Failed to initialize GLAD!");

        glfwDestroyWindow(window);
        glfwTerminate();

        return EXIT_FAILURE;
    }

    GLint success = GL_FALSE;

    const GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_source, nullptr);
    glCompileShader(vertex_shader);

    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        std::println(stderr, "ERROR::SHADER::VERTEX::COMPILATION_FAILED");
        std::println(stderr, "{}", get_shader_info_log(vertex_shader));

        glDeleteShader(vertex_shader);

        glfwDestroyWindow(window);
        glfwTerminate();

        return EXIT_FAILURE;
    }

    const GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_source, nullptr);
    glCompileShader(fragment_shader);

    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        std::println(stderr, "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED");
        std::println(stderr, "{}", get_shader_info_log(fragment_shader));

        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);

        glfwDestroyWindow(window);
        glfwTerminate();

        return EXIT_FAILURE;
    }

    const GLuint shader_program = glCreateProgram();

    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);

    glLinkProgram(shader_program);

    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);

    if (success != GL_TRUE) {
        std::println(stderr, "ERROR::SHADER::PROGRAM::LINKING_FAILED");
        std::println(stderr, "{}", get_program_info_log(shader_program));

        glDeleteProgram(shader_program);

        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);

        glfwDestroyWindow(window);
        glfwTerminate();

        return EXIT_FAILURE;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    float pyramid_vertices[] = {
        -0.5f, 0.0f,  0.5f,      0.0f, 0.0f,
         0.5f, 0.0f,  0.5f,      1.0f, 0.0f,
         0.0f, 1.0f,  0.0f,      0.5f, 1.0f,

         0.5f, 0.0f,  0.5f,      0.0f, 0.0f,
         0.5f, 0.0f, -0.5f,      1.0f, 0.0f,
         0.0f, 1.0f,  0.0f,      0.5f, 1.0f,

         0.5f, 0.0f, -0.5f,      0.0f, 0.0f,
        -0.5f, 0.0f, -0.5f,      1.0f, 0.0f,
         0.0f, 1.0f,  0.0f,      0.5f, 1.0f,

        -0.5f, 0.0f, -0.5f,      0.0f, 0.0f,
        -0.5f, 0.0f,  0.5f,      1.0f, 0.0f,
         0.0f, 1.0f,  0.0f,      0.5f, 1.0f
    };

    GLuint pyramid_vao = 0;
    GLuint pyramid_vbo = 0;

    glGenVertexArrays(1, &pyramid_vao);
    glGenBuffers(1, &pyramid_vbo);

    glBindVertexArray(pyramid_vao);
    glBindBuffer(GL_ARRAY_BUFFER, pyramid_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pyramid_vertices), pyramid_vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    GLuint pyramid_texture = 0;
    glGenTextures(1, &pyramid_texture);
    glBindTexture(GL_TEXTURE_2D, pyramid_texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_set_flip_vertically_on_load(true);

    int tex_width = 0;
    int tex_height = 0;
    int tex_channels = 0;

    const char *texture_path = "resources/textures/pyramid_texture.jpg";
    unsigned char *image_data = stbi_load(texture_path, &tex_width, &tex_height, &tex_channels, 0);

    if (image_data == nullptr) {
        std::println(stderr, "Failed to load texture: {}", texture_path);
    } else {
        const GLenum format = (tex_channels == 4) ? GL_RGBA : GL_RGB;

        glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), tex_width, tex_height, 0, format, GL_UNSIGNED_BYTE, image_data);
        glGenerateMipmap(GL_TEXTURE_2D);

        stbi_image_free(image_data);
    }

    glEnable(GL_DEPTH_TEST);

    struct Pyramid {
        glm::vec3 m_position;
        glm::vec3 m_scale;
        float m_rotation_Y;
    };

    constexpr std::array pyramids{
            Pyramid{.m_position = glm::vec3(-3.0f, 0.0f, 0.0f), .m_scale = glm::vec3(2.3f, 1.46f, 2.3f), .m_rotation_Y = 0.0f},
            Pyramid{.m_position = glm::vec3(0.0f, 0.0f, -1.5f), .m_scale = glm::vec3(2.15f, 1.36f, 2.15f), .m_rotation_Y = 90.0f},
            Pyramid{.m_position = glm::vec3(2.5f, 0.0f, -2.5f), .m_scale = glm::vec3(1.08f, 0.65f, 1.08f), .m_rotation_Y = 45.0f}};

    const GLint model_loc = glGetUniformLocation(shader_program, "model");
    const GLint view_loc = glGetUniformLocation(shader_program, "view");
    const GLint projection_loc = glGetUniformLocation(shader_program, "projection");

    glUseProgram(shader_program);
    glUniform1i(glGetUniformLocation(shader_program, "pyramidTexture"), 0);

    while (!glfwWindowShouldClose(window)) {
        const auto current_frame = static_cast<float>(glfwGetTime());
        delta_time = current_frame - last_frame;
        last_frame = current_frame;

        process_input(window);

        glm::mat4 view = glm::lookAt(camera_position, camera_position + camera_front, camera_up);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader_program);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pyramid_texture);

        glm::mat4 projection = glm::perspective(
                glm::radians(camera_fov),
                static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT),
                0.1f,
                100.0f);

        glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projection_loc, 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(pyramid_vao);

        for (const auto &p: pyramids) {
            auto model = glm::mat4(1.0f);

            model = glm::translate(model, p.m_position);
            model = glm::rotate(model, glm::radians(p.m_rotation_Y), glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, p.m_scale);

            glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 12);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &pyramid_vao);
    glDeleteBuffers(1, &pyramid_vbo);
    glDeleteTextures(1, &pyramid_texture);
    glDeleteProgram(shader_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

void process_input(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    const float camera_speed = 2.5f * delta_time;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera_position += camera_speed * camera_front;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera_position -= camera_speed * camera_front;

    const glm::vec3 camera_right = glm::normalize(glm::cross(camera_front, camera_up));

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera_position -= camera_right * camera_speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera_position += camera_right * camera_speed;
}

void mouse_callback(GLFWwindow *window, const double mouse_x, const double mouse_y) {
    const auto current_mouse_x = static_cast<float>(mouse_x);
    const auto current_mouse_y = static_cast<float>(mouse_y);

    if (is_first_mouse_move) {
        last_mouse_x = current_mouse_x;
        last_mouse_y = current_mouse_y;
        is_first_mouse_move = false;
    }

    const float mouse_delta_x = current_mouse_x - last_mouse_x;
    const float mouse_delta_y = last_mouse_y - current_mouse_y;

    last_mouse_x = current_mouse_x;
    last_mouse_y = current_mouse_y;

    constexpr float mouse_sensitivity = 0.1f;
    camera_yaw += mouse_delta_x * mouse_sensitivity;
    camera_pitch += mouse_delta_y * mouse_sensitivity;

    camera_pitch = std::clamp(camera_pitch, -89.0f, 89.0f);

    const float yaw_rad = glm::radians(camera_yaw);
    const float pitch_rad = glm::radians(camera_pitch);

    const glm::vec3 new_front(
            std::cos(yaw_rad) * std::cos(pitch_rad),
            std::sin(pitch_rad),
            std::sin(yaw_rad) * std::cos(pitch_rad));

    camera_front = glm::normalize(new_front);
}

void scroll_callback(GLFWwindow *window, double scroll_x, double scroll_y) {
    constexpr float min_fov = 1.0f;
    constexpr float max_fov = 45.0f;
    constexpr float zoom_sensitivity = 1.0f;

    camera_fov -= static_cast<float>(scroll_y) * zoom_sensitivity;
    camera_fov = std::clamp(camera_fov, min_fov, max_fov);
}

void framebuffer_size_callback(GLFWwindow *window, const int width, const int height) {
    glViewport(0, 0, width, height);
}

std::string get_shader_info_log(const GLuint shader) {
    GLint log_length = 0;

    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);

    if (log_length <= 1)
        return {};

    std::string info_log(static_cast<std::size_t>(log_length), '\0');

    GLsizei characters_written = 0;

    glGetShaderInfoLog(shader, static_cast<GLsizei>(info_log.size()), &characters_written, info_log.data());
    info_log.resize(static_cast<std::size_t>(characters_written));

    return info_log;
}

std::string get_program_info_log(const GLuint program) {
    GLint log_length = 0;

    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);

    if (log_length <= 1)
        return {};

    std::string info_log(static_cast<std::size_t>(log_length), '\0');

    GLsizei characters_written = 0;

    glGetProgramInfoLog(program, static_cast<GLsizei>(info_log.size()), &characters_written, info_log.data());
    info_log.resize(static_cast<std::size_t>(characters_written));

    return info_log;
}
