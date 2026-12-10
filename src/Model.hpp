#pragma once

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <utility>

#include <glm/glm.hpp>

#include "Mesh.hpp"
#include "OBJloader.hpp"
#include "ShaderProgram.hpp"

class Model {
public:
    Model() = delete;
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    explicit Model(const std::filesystem::path& filename)
    {
        std::vector<Vertex> vertices;
        std::vector<GLuint> indices;
        if (!loadOBJ(filename, vertices, indices))
            throw std::runtime_error("Failed to load model: " + filename.string());
        mesh_ = std::make_unique<Mesh>(std::move(vertices), std::move(indices));
    }

    void set_model_matrix(const glm::mat4& model_matrix)
    {
        model_matrix_ = model_matrix;
    }

    void draw(const ShaderProgram& shader) const
    {
        shader.setUniform("uM_m", model_matrix_);
        mesh_->draw();
    }

private:
    std::unique_ptr<Mesh> mesh_;
    glm::mat4 model_matrix_{1.0f};
};
