#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json.hpp>

#include "App.hpp"
#include "gl_err_callback.hpp"

namespace {
    constexpr int GL_REQUIRED_MAJOR = 4;
    constexpr int GL_REQUIRED_MINOR = 6;

    // glGetString() may return nullptr
    const char* gl_string(GLenum name)
    {
        const GLubyte* s = glGetString(name);
        return s ? reinterpret_cast<const char*>(s) : "<Unknown>";
    }
}

App::~App()
{
    model.reset();
    shader_program.reset();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    if (window)
        glfwDestroyWindow(window);
    if (glfw_initialized)
        glfwTerminate();
    std::cout << "Bye!\n";
}

void App::init()
{
    load_config("resources/app_settings.json");
    init_glfw();
    init_glew();
    glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
    update_projection_matrix();
    print_gl_info();
    init_gl_debug();
    set_vsync(vsync_on);

    init_assets();
    init_imgui();

    glfwShowWindow(window);
}

void App::load_config(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Config '" << path.generic_string() << "' not found, using defaults.\n";
        return;
    }

    nlohmann::json settings = nlohmann::json::parse(file); // throws on malformed JSON

    if (settings["appname"].is_string())
        app_name = settings["appname"].get<std::string>();
    if (settings["default_resolution"]["x"].is_number_integer())
        window_width = settings["default_resolution"]["x"].get<int>();
    if (settings["default_resolution"]["y"].is_number_integer())
        window_height = settings["default_resolution"]["y"].get<int>();
    if (settings["vsync"].is_boolean())
        vsync_on = settings["vsync"].get<bool>();

    if (window_width <= 0 || window_height <= 0)
        throw std::runtime_error(std::format("Invalid window size in config: {}x{}", window_width, window_height));
}

void App::init_glfw()
{
    // must be set before glfwInit() to catch init errors
    glfwSetErrorCallback(error_callback);

    if (!glfwInit())
        throw std::runtime_error("GLFW initialization failed.");
    glfw_initialized = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_REQUIRED_MAJOR);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_REQUIRED_MINOR);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_DEBUG, GLFW_TRUE);

    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // for macOS

    window = glfwCreateWindow(window_width, window_height, app_name.c_str(), nullptr, nullptr);
    if (!window)
        throw std::runtime_error(std::format("Failed to create window with OpenGL {}.{} CORE context.",
            GL_REQUIRED_MAJOR, GL_REQUIRED_MINOR));

    glfwMakeContextCurrent(window);

    glfwSetWindowUserPointer(window, this);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); //disable emouse cursor
    glfwSetFramebufferSizeCallback(window, fbsize_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
}

void App::init_glew()
{
    GLenum err = glewInit();
    if (err != GLEW_OK)
        throw std::runtime_error(std::string("GLEW init failed: ") +
            reinterpret_cast<const char*>(glewGetErrorString(err)));

    std::cout << "GLFW " << glfwGetVersionString() << '\n';
    std::cout << "GLEW " << glewGetString(GLEW_VERSION) << '\n';
}

void App::init_assets(){
    shader_program = std::make_unique<ShaderProgram>(
        std::filesystem::path{"resources/shaders/basic.vert"},
        std::filesystem::path{"resources/shaders/basic.frag"});
    model = std::make_unique<Model>("resources/models/bunny_tri_vn.obj");
}

void App::print_gl_info()
{
    std::cout << "GL vendor:   " << gl_string(GL_VENDOR) << '\n'
              << "GL renderer: " << gl_string(GL_RENDERER) << '\n'
              << "GL version:  " << gl_string(GL_VERSION) << '\n'
              << "GLSL:        " << gl_string(GL_SHADING_LANGUAGE_VERSION) << '\n';

    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    std::cout << "GL context:  " << major << '.' << minor;
    if (major < GL_REQUIRED_MAJOR || (major == GL_REQUIRED_MAJOR && minor < GL_REQUIRED_MINOR))
        throw std::runtime_error(std::format("OpenGL {}.{} required, got {}.{}",
            GL_REQUIRED_MAJOR, GL_REQUIRED_MINOR, major, minor));

    GLint profile = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    if (profile & GL_CONTEXT_CORE_PROFILE_BIT)
        std::cout << " CORE profile";
    else if (profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT)
        std::cout << " COMPATIBILITY profile";
    else
        throw std::runtime_error("Unknown GL context profile.");

    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    std::cout << "\nGL flags:   ";
    if (flags & GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT) std::cout << " FORWARD_COMPATIBLE";
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)              std::cout << " DEBUG";
    if (flags & GL_CONTEXT_FLAG_ROBUST_ACCESS_BIT)      std::cout << " ROBUST_ACCESS";
    if (flags & GL_CONTEXT_FLAG_NO_ERROR_BIT)           std::cout << " NO_ERROR";
    if (flags == 0)                                     std::cout << " <none>";
    std::cout << '\n';
}

void App::init_gl_debug()
{
    if (!GLEW_ARB_debug_output) {
        std::cout << "GL_DEBUG NOT SUPPORTED!\n";
        return;
    }

    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // report on the offending call, like glGetError()
    glDebugMessageCallback(MessageCallback, nullptr);

    // suppress noisy notifications (buffer placement info etc.)
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);

    std::cout << "GL_DEBUG enabled.\n";
}

void App::set_vsync(bool on)
{
    vsync_on = on;
    glfwSwapInterval(vsync_on ? 1 : 0);
    update_title();
}

void App::update_title()
{
    std::string title = std::format("{} | FPS: {:.0f} | VSync: {}", app_name, fps, vsync_on ? "ON" : "OFF");
    glfwSetWindowTitle(window, title.c_str());
}

int App::run()
{
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    double last_time = glfwGetTime();
    double previous_frame_time = last_time;
    int frames = 0;

    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float delta_time = static_cast<float>(std::min(now - previous_frame_time, 0.1));
        previous_frame_time = now;
        process_input(delta_time);

        if (show_imgui) {
            render_imgui();
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader_program->use();
        const glm::mat4 view_matrix = orbit_camera
            ? camera.get_orbit_view_matrix(model_position, 3.0f)
            : camera.get_view_matrix();
        shader_program->setUniform("uV_m", view_matrix);
        shader_program->setUniform("uP_m", projection_matrix);
        shader_program->setUniform("uniform_Color", glm::vec4(1.0f));

        const float light_angle = static_cast<float>(now * 0.2);
        directional_light.direction = glm::normalize(glm::vec3(
            -0.45f * std::cos(light_angle),
            -0.75f,
            -0.65f));
        shader_program->setUniform("uLightDirection", directional_light.direction);
        shader_program->setUniform("uAmbientColor", directional_light.ambient);
        shader_program->setUniform("uDiffuseColor", directional_light.diffuse);
        shader_program->setUniform("uSpecularColor", directional_light.specular);
        shader_program->setUniform("uShininess", directional_light.shininess);

        glm::mat4 model_matrix{1.0f};
        model_matrix = glm::translate(model_matrix, model_position);
        model_matrix = glm::rotate(model_matrix, glm::radians(model_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        model_matrix = glm::rotate(model_matrix, glm::radians(model_rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model_matrix = glm::rotate(model_matrix, glm::radians(model_rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        model_matrix = glm::scale(model_matrix, glm::vec3(model_scale));
        model->set_model_matrix(model_matrix);
        model->draw(*shader_program);
        // ... draw calls ...

        if (show_imgui) {
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        ++frames;
        double elapsed = now - last_time;
        if (elapsed >= 1.0) {
            fps = frames / elapsed;
            frames = 0;
            last_time = now;
            update_title();
        }
    }
    return EXIT_SUCCESS;
}

void App::update_projection_matrix()
{
    framebuffer_width = std::max(framebuffer_width, 1);
    framebuffer_height = std::max(framebuffer_height, 1);
    projection_matrix = glm::perspective(
        glm::radians(field_of_view),
        static_cast<float>(framebuffer_width) / static_cast<float>(framebuffer_height),
        0.1f,
        100.0f);
    glViewport(0, 0, framebuffer_width, framebuffer_height);
}

void App::process_input(float delta_time)
{
    camera.process_keyboard(window, delta_time);
    const float movement = delta_time;
    const float rotation = 90.0f * delta_time;

    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS)
        model_position.x -= movement;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS)
        model_position.x += movement;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS)
        model_position.y += movement;
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS)
        model_position.y -= movement;
    if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS)
        model_position.z -= movement;
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS)
        model_position.z += movement;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        model_rotation.x += rotation;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        model_rotation.x -= rotation;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        model_rotation.y -= rotation;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        model_rotation.y += rotation;
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
        model_scale = std::max(0.1f, model_scale - movement);
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
        model_scale = std::min(5.0f, model_scale + movement);
}

//
// callbacks
//

void App::error_callback(int error, const char* description)
{
    // Do not throw here: exceptions must not unwind through GLFW's C code.
    // Failures are detected by return values (glfwInit, glfwCreateWindow...) and thrown there.
    std::cerr << "GLFW error " << error << ": " << description << '\n';
}

void App::key_callback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (action != GLFW_PRESS)
        return;

    switch (key) {
    case GLFW_KEY_ESCAPE:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        break;
    case GLFW_KEY_V: {
        App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        app->set_vsync(!app->vsync_on);
        std::cout << "VSync " << (app->vsync_on ? "ON" : "OFF") << '\n';
        break;
    }
    case GLFW_KEY_F11: {
        App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        app->change_screen_mode();
        break;
    }
    case GLFW_KEY_C: {
        App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        app->orbit_camera = !app->orbit_camera;
        std::cout << "Camera mode: " << (app->orbit_camera ? "orbit" : "free-fly") << '\n';
        break;
    }
    default:
        break;
    }
}

void App::fbsize_callback(GLFWwindow* window, int width, int height)
{
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    app->framebuffer_width = width;
    app->framebuffer_height = height;
    app->update_projection_matrix();
}

void App::mouse_button_callback(GLFWwindow* window, int button, int action, int /*mods*/)
{
    int mode = glfwGetInputMode(window, GLFW_CURSOR);
    if (action == GLFW_PRESS){
        switch (button) {
            case GLFW_MOUSE_BUTTON_LEFT:
                if (mode == GLFW_CURSOR_DISABLED) {
                    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
                    std::cout << "Mouse button " << button << " click at [" << app->cursor_x << ", " << app->cursor_y << "]\n";
                }
                
                break;
            case GLFW_MOUSE_BUTTON_RIGHT:
                if (mode == GLFW_CURSOR_DISABLED)
                    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); //enable mouse cursor
                else
                    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); //disable mouse cursor
                static_cast<App*>(glfwGetWindowUserPointer(window))->first_mouse_position = true;
                break;
            default:
                break;
        }
    }
        

    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    std::cout << "Mouse button " << button << " click at [" << app->cursor_x << ", " << app->cursor_y << "]\n";
}

void App::cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
        if (app->first_mouse_position) {
            app->cursor_x = xpos;
            app->cursor_y = ypos;
            app->first_mouse_position = false;
            return;
        }
        app->camera.process_mouse_movement(
            static_cast<float>(xpos - app->cursor_x),
            static_cast<float>(app->cursor_y - ypos));
    } else {
        app->first_mouse_position = true;
    }
    app->cursor_x = xpos;
    app->cursor_y = ypos;
}

void App::scroll_callback(GLFWwindow* window, double /*xoffset*/, double yoffset)
{
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    app->field_of_view = std::clamp(
        app->field_of_view - static_cast<float>(yoffset) * 2.0f,
        20.0f,
        90.0f);
    app->update_projection_matrix();
}

void App::render_imgui(){
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    if (this->show_imgui) {
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(250, 100));
        ImGui::Begin("Info");
        ImGui::Text("V-Sync: %s", this->vsync_on ? "ON" : "OFF");
        ImGui::Text("FPS: %.2f", this->fps);
        ImGui::End();
    }
}

void App::init_imgui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;  // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;   // Enable Gamepad Controls

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init();
    std::cout <<"ImGUI version: " << ImGui::GetVersion() << " initialised" << '\n';
}
void App::change_screen_mode()
{
    App::full_screen = !App::full_screen;

	GLFWmonitor* monitor = glfwGetPrimaryMonitor(); // Get the primary monitor because current monitor is not easy to detect in GLFW
	const GLFWvidmode* Gmode = glfwGetVideoMode(monitor);

    if (App::full_screen) {
		glfwGetWindowPos(window, &window_pos_x, &window_pos_y);
		glfwGetWindowSize(window, &window_width, &window_height);
		/*std::cout << "Windowed mode" << std::endl;
		std::cout << "Window position: " << window_pos_x << ", " << window_pos_y << std::endl;
		std::cout << "Window size: " << window_width << ", " << window_height << std::endl;*/
		glfwSetWindowMonitor(window, monitor, 0, 0, Gmode->width, Gmode->height, Gmode->refreshRate);
    }
    else {
        glfwSetWindowMonitor(window, nullptr, window_pos_x, window_pos_y, window_width, window_height, 0);
    }
}