#pragma once

struct GLFWwindow;

// ImGui for one GLFW window with an OpenGL 4.6 context.
// Its input callbacks chain to the ones already set on the window, so set those first.
// Destroy before the window.
class Gui {
public:
    explicit Gui(GLFWwindow* window);
    ~Gui();
    Gui(const Gui&) = delete;
    Gui& operator=(const Gui&) = delete;

    void begin_frame();
    void end_frame(); // renders everything drawn since begin_frame
};
