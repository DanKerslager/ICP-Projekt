#pragma once

#include <filesystem>

#include <GL/glew.h>
#include <glm/glm.hpp>

// Vertex + fragment shader program, loaded from files. Needs a GL context.
class Shader {
public:
    Shader(const std::filesystem::path& vertex, const std::filesystem::path& fragment); // throws with the compile log
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;

    void set(const char* name, const glm::mat4& value) const;
    void set(const char* name, const glm::mat3& value) const;
    void set(const char* name, const glm::vec3& value) const;
    void set(const char* name, const glm::vec4& value) const;

private:
    GLuint program = 0;
};
