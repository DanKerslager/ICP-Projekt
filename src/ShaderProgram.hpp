#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

class ShaderProgram {
public:
    ShaderProgram() = delete;
    ShaderProgram(const std::string& vertex_shader_code,
                  const std::string& fragment_shader_code);
    ShaderProgram(const std::filesystem::path& vertex_shader_file,
                  const std::filesystem::path& fragment_shader_file);

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    ShaderProgram(ShaderProgram&& other) noexcept;
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;
    ~ShaderProgram();

    void use() const;
    void deactivate() const;
    GLuint getID() const;
    GLint getAttribLocation(const std::string& name) const;

    void setUniform(const std::string& name, GLfloat value) const;
    void setUniform(const std::string& name, GLint value) const;
    void setUniform(const std::string& name, const glm::vec3& value) const;
    void setUniform(const std::string& name, const glm::vec4& value) const;
    void setUniform(const std::string& name, const glm::mat3& value) const;
    void setUniform(const std::string& name, const glm::mat4& value) const;
    void setUniform(const std::string& name, const std::vector<GLint>& values) const;
    void setUniform(const std::string& name, const std::vector<GLfloat>& values) const;
    void setUniform(const std::string& name, const std::vector<glm::vec3>& values) const;

private:
    GLuint id_{0};
    mutable std::unordered_map<std::string, GLint> uniform_location_cache_;

    GLint getUniformLocation(const std::string& name) const;
    static std::string readFile(const std::filesystem::path& filename);
    static GLuint compileShader(const std::string& source, GLenum type);
    static GLuint linkProgram(GLuint vertex_shader, GLuint fragment_shader);
    static std::string getShaderInfoLog(GLuint shader);
    static std::string getProgramInfoLog(GLuint program);
};
