#pragma once

#include <glm/glm.hpp>

#include "Mesh.h"
#include "Shader.h"

// Draws simple lit 3D shapes: spheres and cylinders, one color each (alpha < 1 with transparent mode).
// Needs a GL context. Each frame: begin(), shapes, end().
class Renderer {
public:
    Renderer(); // loads resources/shaders/basic.*

    void begin(const glm::mat4& view_projection); // opaque mode
    void set_transparent(bool on);                // blending, no depth writes; draw after the opaque shapes
    void end();                                   // back to default GL state (glClear skips depth when depth writes are off)

    void sphere(glm::vec3 center, float radius, glm::vec4 color);
    void cylinder(glm::vec3 from, glm::vec3 to, float radius, glm::vec4 color);

private:
    Shader shader;
    Mesh sphere_mesh;
    Mesh cylinder_mesh;

    void draw(const Mesh& mesh, const glm::mat4& model, glm::vec4 color);
};
