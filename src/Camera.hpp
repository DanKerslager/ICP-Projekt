#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    glm::vec3 position{0.0f, 0.0f, 3.0f};
    float movement_speed{2.5f};
    float mouse_sensitivity{0.1f};

    glm::mat4 get_view_matrix() const
    {
        return glm::lookAt(position, position + front_, up_);
    }

    glm::mat4 get_orbit_view_matrix(const glm::vec3& target, float distance) const
    {
        return glm::lookAt(target - front_ * distance, target, up_);
    }

    void process_keyboard(GLFWwindow* window, float delta_time)
    {
        glm::vec3 direction{0.0f};
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            direction += front_;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            direction -= front_;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            direction += right_;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            direction -= right_;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            direction += world_up_;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            direction -= world_up_;

        if (glm::length(direction) == 0.0f)
            return;

        float speed = movement_speed;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS
            || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS)
            speed *= 2.0f;
        position += glm::normalize(direction) * speed * delta_time;
    }

    void process_mouse_movement(float x_offset, float y_offset)
    {
        yaw_ += x_offset * mouse_sensitivity;
        pitch_ += y_offset * mouse_sensitivity;
        pitch_ = glm::clamp(pitch_, -89.0f, 89.0f);

        const glm::vec3 direction{
            cos(glm::radians(yaw_)) * cos(glm::radians(pitch_)),
            sin(glm::radians(pitch_)),
            sin(glm::radians(yaw_))
        };
        front_ = glm::normalize(direction);
        right_ = glm::normalize(glm::cross(front_, world_up_));
        up_ = glm::normalize(glm::cross(right_, front_));
    }

private:
    const glm::vec3 world_up_{0.0f, 1.0f, 0.0f};
    glm::vec3 front_{0.0f, 0.0f, -1.0f};
    glm::vec3 right_{1.0f, 0.0f, 0.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    float yaw_{-90.0f};
    float pitch_{0.0f};
};
