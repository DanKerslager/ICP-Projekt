#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"

namespace {
    GLuint compile(GLenum type, const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file)
            throw std::runtime_error("Can not open shader: " + path.generic_string());
        std::stringstream text;
        text << file.rdbuf();
        std::string source = text.str();
        const char* source_ptr = source.c_str();

        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source_ptr, nullptr);
        glCompileShader(shader);

        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            glDeleteShader(shader);
            throw std::runtime_error("Shader " + path.generic_string() + " failed to compile:\n" + log);
        }
        return shader;
    }
}

Shader::Shader(const std::filesystem::path& vertex, const std::filesystem::path& fragment)
{
    GLuint vs = compile(GL_VERTEX_SHADER, vertex);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragment);
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs); // the program keeps them as long as it needs them
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error("Shader " + vertex.generic_string() + " + " + fragment.generic_string() + " failed to link:\n" + log);
    }
}

Shader::~Shader()
{
    glDeleteProgram(program);
}

void Shader::use() const
{
    glUseProgram(program);
}

void Shader::set(const char* name, const glm::mat4& value) const
{
    glProgramUniformMatrix4fv(program, glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::mat3& value) const
{
    glProgramUniformMatrix3fv(program, glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::vec3& value) const
{
    glProgramUniform3fv(program, glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::vec4& value) const
{
    glProgramUniform4fv(program, glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}
