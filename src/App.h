#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "audio/ClapDetector.h"
#include "audio/Music.h"
#include "game/Game.h"
#include "tracking/Pipeline.h"
#include "view/CameraPreview.h"
#include "view/GameView.h"
#include "view/Gui.h"
#include "view/Menu.h"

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
    float clap_db = -30.0f;   // ClapDetector min_db

    // runtime state
    GLFWwindow* window = nullptr;
    bool glfw_initialized = false;
    double fps = 0.0;
    double cursor_x = 0.0;
    double cursor_y = 0.0;

    // need the GL context: created in init, destroyed first in ~App
    std::optional<Gui> gui;
    std::optional<CameraPreview> camera;
    std::optional<GameView> game_view;
    bool show_debug = false; // [D]

    std::unique_ptr<Pipeline> pipeline;
    std::uint64_t last_result = 0; // id of the newest tracking result used
    BodyPose player;               // from that result

    std::vector<Level> levels; // from resources/levels, for the menu
    int selected_level = 0;
    std::optional<Game> game;  // empty = in the menu
    double song_starts_at = 0.0; // glfwGetTime of the end of the countdown; 0 = song started
    Music music;               // its position is the game clock
    std::optional<ClapDetector> clap_detector; // empty = no microphone
    double last_clap = -1e9;   // glfwGetTime of the last heard clap

    void load_config(const std::filesystem::path& path);
    void save_clap_threshold(const std::filesystem::path& path); // into the config, as set in the menu
    void init_glfw();
    void init_glew();
    void init_gl_debug();
    void print_gl_info();

    void play_level(Level level); // countdown, then the song; by value: restart passes the running game's level
    void quit_level();            // back to the menu
    void update_countdown();      // starts the song when the countdown is over
    void update_tracking(); // newest tracking result, if there is one: scoring + camera preview
    void update_claps();    // claps heard since the last frame: scoring + effect
    void draw();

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
