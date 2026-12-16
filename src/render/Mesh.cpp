#include <cstddef>

#include <glm/gtc/constants.hpp>

#include "Mesh.h"

namespace {
    // triangles between neighbouring rows of a (rows + 1) x (columns + 1) vertex grid
    std::vector<GLuint> grid_indices(int rows, int columns)
    {
        std::vector<GLuint> indices;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                GLuint a = i * (columns + 1) + j; // this row
                GLuint b = a + columns + 1;       // next row
                indices.insert(indices.end(), { a, b, a + 1, a + 1, b, b + 1 });
            }
        }
        return indices;
    }
}

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices)
    : index_count(static_cast<GLsizei>(indices.size()))
{
    glCreateBuffers(1, &vbo);
    glNamedBufferStorage(vbo, vertices.size() * sizeof(Vertex), vertices.data(), 0);
    glCreateBuffers(1, &ebo);
    glNamedBufferStorage(ebo, indices.size() * sizeof(GLuint), indices.data(), 0);

    glCreateVertexArrays(1, &vao);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, ebo);
    glEnableVertexArrayAttrib(vao, 0);
    glVertexArrayAttribFormat(vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
    glVertexArrayAttribBinding(vao, 0, 0);
    glEnableVertexArrayAttrib(vao, 1);
    glVertexArrayAttribFormat(vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
    glVertexArrayAttribBinding(vao, 1, 0);
}

Mesh::~Mesh()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
}

void Mesh::draw() const
{
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
}

Mesh Mesh::sphere(int slices, int stacks)
{
    std::vector<Vertex> vertices;
    for (int i = 0; i <= stacks; ++i) {
        float phi = glm::pi<float>() * i / stacks; // 0 = top
        for (int j = 0; j <= slices; ++j) {
            float theta = glm::two_pi<float>() * j / slices;
            glm::vec3 p(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            vertices.push_back({ p, p }); // unit sphere: normal = position
        }
    }
    return Mesh(vertices, grid_indices(stacks, slices));
}

Mesh Mesh::cylinder(int slices)
{
    std::vector<Vertex> vertices;
    for (int i = 0; i <= 1; ++i) {
        for (int j = 0; j <= slices; ++j) {
            float theta = glm::two_pi<float>() * j / slices;
            glm::vec3 normal(std::cos(theta), 0.0f, std::sin(theta));
            vertices.push_back({ normal + glm::vec3(0.0f, float(i), 0.0f), normal });
        }
    }
    return Mesh(vertices, grid_indices(1, slices));
}
