#pragma once

#include <filesystem>
#include <memory>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "assets.hpp"
#include "Camera.hpp"
#include "Model.hpp"
#include "ShaderProgram.hpp"

class App {
public:
    App() = default;
    ~App();

    void init();   // throws std::runtime_error on failure
    int run();
    void destroy();
    

private:
    struct DirectionalLight {
        glm::vec3 direction{-0.45f, -0.75f, -0.65f};
        glm::vec3 ambient{0.12f};
        glm::vec3 diffuse{0.9f};
        glm::vec3 specular{0.35f};
        float shininess{32.0f};
    };

    // config (overridden by resources/app_settings.json)
    std::string app_name = "ICP";
    int window_width = 800;
    int window_height = 600;
    int window_pos_x = 0;
    int window_pos_y = 0;
    bool vsync_on = true;
    bool full_screen{false};
    bool show_imgui{true};

    // runtime state
    GLFWwindow* window = nullptr;
    bool glfw_initialized = false;
    double fps = 0.0;
    double cursor_x = 0.0;
    double cursor_y = 0.0;
    bool first_mouse_position = true;
    int framebuffer_width = 1;
    int framebuffer_height = 1;
    float field_of_view = 60.0f;
    glm::mat4 projection_matrix{1.0f};
    Camera camera;
    bool orbit_camera = false;
    glm::vec3 model_position{0.0f};
    glm::vec3 model_rotation{0.0f};
    float model_scale = 1.0f;
    DirectionalLight directional_light;

    void load_config(const std::filesystem::path& path);
    void init_glfw();
    void init_glew();
    void init_gl_debug();
    void print_gl_info();
    void init_assets();
    void init_imgui();
    void render_imgui();
    void change_screen_mode();
    void update_projection_matrix();
    void process_input(float delta_time);
    

    void set_vsync(bool on);
    void update_title();

    // GLFW callbacks (static: GLFW is a C API; App* is fetched via glfwGetWindowUserPointer)
    static void error_callback(int error, const char* description);
    static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void fbsize_callback(GLFWwindow* window, int width, int height);
    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
    static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
    static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

    //loading assets
    std::unique_ptr<ShaderProgram> shader_program;
    std::unique_ptr<Model> model;
};
