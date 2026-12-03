#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <opencv2/core.hpp>

#include "audio/Music.h"
#include "game/Game.h"
#include "tracking/Pipeline.h"

class App {
public:
    App() = default;
    ~App();

    void init(const std::string& video_source); // empty = camera 0; throws std::runtime_error on failure
    int run();

private:
    // config (overridden by resources/app_settings.json)
    std::string app_name = "ICP";
    int window_width = 800;
    int window_height = 600;
    bool vsync_on = true;
    std::string level_path; // empty = no level, no music

    // runtime state
    GLFWwindow* window = nullptr;
    bool glfw_initialized = false;
    double fps = 0.0;
    double cursor_x = 0.0;
    double cursor_y = 0.0;

    // camera view: tracking results drawn by OpenCV, uploaded to a texture, blitted to the window
    std::unique_ptr<Pipeline> pipeline;
    std::uint64_t shown_result = 0; // id of the result in the texture
    cv::Mat view;                   // camera image with overlay, mirrored
    GLuint camera_texture = 0;
    GLuint camera_fbo = 0;          // camera_texture attached, read side of the blit

    std::optional<Game> game; // empty = no level
    Music music;              // its position is the game clock

    void load_config(const std::filesystem::path& path);
    void init_glfw();
    void init_glew();
    void init_gl_debug();
    void print_gl_info();

    void start_level();     // (re)starts the song and the scoring
    void update_tracking(); // newest tracking result, if there is one: scoring + camera texture
    void upload_camera_view(const TrackingResult& result);
    void draw_camera_view();

    void set_vsync(bool on);
    void update_title();

    // GLFW callbacks (static: GLFW is a C API; App* is fetched via glfwGetWindowUserPointer)
    static void error_callback(int error, const char* description);
    static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void fbsize_callback(GLFWwindow* window, int width, int height);
    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
    static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
    static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
};
