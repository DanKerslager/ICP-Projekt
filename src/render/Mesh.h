#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
};

// Indexed triangle mesh on the GPU. Needs a GL context.
class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

    static Mesh sphere(int slices, int stacks); // radius 1, center 0
    static Mesh cylinder(int slices);           // radius 1, along y from 0 to 1, no caps

private:
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei index_count = 0;
};
