#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include "Renderer.h"

Renderer::Renderer()
    : shader("resources/shaders/basic.vert", "resources/shaders/basic.frag"),
      sphere_mesh(Mesh::sphere(24, 16)),
      cylinder_mesh(Mesh::cylinder(16))
{
    shader.set("light_direction", glm::normalize(glm::vec3(-0.4f, 0.8f, 0.6f))); // toward the light: upper left front
}

void Renderer::begin(const glm::mat4& view_projection)
{
    shader.use();
    shader.set("view_projection", view_projection);
    glEnable(GL_DEPTH_TEST);
    set_transparent(false);
}

void Renderer::set_transparent(bool on)
{
    if (on) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else {
        glDisable(GL_BLEND);
    }
    glDepthMask(on ? GL_FALSE : GL_TRUE); // transparent shapes do not hide what is drawn after them
}

void Renderer::end()
{
    set_transparent(false);
    glDisable(GL_DEPTH_TEST);
}

void Renderer::sphere(glm::vec3 center, float radius, glm::vec4 color)
{
    glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), center), glm::vec3(radius));
    draw(sphere_mesh, model, color);
}

void Renderer::cylinder(glm::vec3 from, glm::vec3 to, float radius, glm::vec4 color)
{
    glm::vec3 axis = to - from;
    float length = glm::length(axis);
    if (length < 1e-6f)
        return;
    // unit cylinder (y 0..1) turned from y to the axis, stretched to the length
    glm::mat4 model = glm::translate(glm::mat4(1.0f), from)
        * glm::mat4_cast(glm::rotation(glm::vec3(0.0f, 1.0f, 0.0f), axis / length))
        * glm::scale(glm::mat4(1.0f), glm::vec3(radius, length, radius));
    draw(cylinder_mesh, model, color);
}

void Renderer::draw(const Mesh& mesh, const glm::mat4& model, glm::vec4 color)
{
    shader.set("model", model);
    shader.set("normal_matrix", glm::inverseTranspose(glm::mat3(model))); // keeps normals right under non-uniform scale
    shader.set("color", color);
    mesh.draw();
}
