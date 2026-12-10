#include "ShaderProgram.hpp"

#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <glm/gtc/type_ptr.hpp>

ShaderProgram::ShaderProgram(const std::string& vertex_shader_code,
                             const std::string& fragment_shader_code)
{
    const GLuint vertex_shader = compileShader(vertex_shader_code, GL_VERTEX_SHADER);
    GLuint fragment_shader = 0;
    try {
        fragment_shader = compileShader(fragment_shader_code, GL_FRAGMENT_SHADER);
    } catch (...) {
        glDeleteShader(vertex_shader);
        throw;
    }

    id_ = linkProgram(vertex_shader, fragment_shader);
}

ShaderProgram::ShaderProgram(const std::filesystem::path& vertex_shader_file,
                             const std::filesystem::path& fragment_shader_file)
    : ShaderProgram(readFile(vertex_shader_file), readFile(fragment_shader_file))
{
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
    : id_(std::exchange(other.id_, 0)),
      uniform_location_cache_(std::move(other.uniform_location_cache_))
{
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
    if (this != &other) {
        if (id_ != 0)
            glDeleteProgram(id_);
        id_ = std::exchange(other.id_, 0);
        uniform_location_cache_ = std::move(other.uniform_location_cache_);
    }
    return *this;
}

ShaderProgram::~ShaderProgram()
{
    if (id_ != 0)
        glDeleteProgram(id_);
}

void ShaderProgram::use() const
{
    glUseProgram(id_);
}

void ShaderProgram::deactivate() const
{
    glUseProgram(0);
}

GLuint ShaderProgram::getID() const
{
    return id_;
}

GLint ShaderProgram::getAttribLocation(const std::string& name) const
{
    const GLint location = glGetAttribLocation(id_, name.c_str());
    if (location == -1)
        std::cerr << "No active vertex attribute named '" << name << "'.\n";
    return location;
}

GLint ShaderProgram::getUniformLocation(const std::string& name) const
{
    const auto cached = uniform_location_cache_.find(name);
    if (cached != uniform_location_cache_.end())
        return cached->second;

    const GLint location = glGetUniformLocation(id_, name.c_str());
    if (location == -1)
        std::cerr << "No active uniform named '" << name << "'.\n";
    uniform_location_cache_.emplace(name, location);
    return location;
}

void ShaderProgram::setUniform(const std::string& name, GLfloat value) const
{
    glProgramUniform1f(id_, getUniformLocation(name), value);
}

void ShaderProgram::setUniform(const std::string& name, GLint value) const
{
    glProgramUniform1i(id_, getUniformLocation(name), value);
}

void ShaderProgram::setUniform(const std::string& name, const glm::vec3& value) const
{
    glProgramUniform3fv(id_, getUniformLocation(name), 1, glm::value_ptr(value));
}

void ShaderProgram::setUniform(const std::string& name, const glm::vec4& value) const
{
    glProgramUniform4fv(id_, getUniformLocation(name), 1, glm::value_ptr(value));
}

void ShaderProgram::setUniform(const std::string& name, const glm::mat3& value) const
{
    glProgramUniformMatrix3fv(id_, getUniformLocation(name), 1, GL_FALSE,
                              glm::value_ptr(value));
}

void ShaderProgram::setUniform(const std::string& name, const glm::mat4& value) const
{
    glProgramUniformMatrix4fv(id_, getUniformLocation(name), 1, GL_FALSE,
                              glm::value_ptr(value));
}

void ShaderProgram::setUniform(const std::string& name,
                               const std::vector<GLint>& values) const
{
    if (values.empty())
        return;
    if (values.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::length_error("Too many values for uniform '" + name + "'.");
    glProgramUniform1iv(id_, getUniformLocation(name),
                        static_cast<GLsizei>(values.size()), values.data());
}

void ShaderProgram::setUniform(const std::string& name,
                               const std::vector<GLfloat>& values) const
{
    if (values.empty())
        return;
    if (values.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::length_error("Too many values for uniform '" + name + "'.");
    glProgramUniform1fv(id_, getUniformLocation(name),
                        static_cast<GLsizei>(values.size()), values.data());
}

void ShaderProgram::setUniform(const std::string& name,
                               const std::vector<glm::vec3>& values) const
{
    if (values.empty())
        return;
    if (values.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::length_error("Too many values for uniform '" + name + "'.");
    glProgramUniform3fv(id_, getUniformLocation(name),
                        static_cast<GLsizei>(values.size()),
                        glm::value_ptr(values.front()));
}

std::string ShaderProgram::readFile(const std::filesystem::path& filename)
{
    std::ifstream file(filename);
    if (!file)
        throw std::runtime_error("Unable to open shader file: " + filename.string());

    std::ostringstream contents;
    contents << file.rdbuf();
    if (file.bad())
        throw std::runtime_error("Unable to read shader file: " + filename.string());
    return contents.str();
}

GLuint ShaderProgram::compileShader(const std::string& source, GLenum type)
{
    const GLuint shader = glCreateShader(type);
    if (shader == 0)
        throw std::runtime_error("Unable to create OpenGL shader.");

    const char* source_data = source.c_str();
    glShaderSource(shader, 1, &source_data, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        const std::string log = getShaderInfoLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed:\n" + log);
    }
    return shader;
}

GLuint ShaderProgram::linkProgram(GLuint vertex_shader, GLuint fragment_shader)
{
    const GLuint program = glCreateProgram();
    if (program == 0) {
        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);
        throw std::runtime_error("Unable to create OpenGL shader program.");
    }

    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);

    GLint status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    const std::string log = status == GL_TRUE ? std::string{} : getProgramInfoLog(program);

    glDetachShader(program, vertex_shader);
    glDetachShader(program, fragment_shader);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    if (status != GL_TRUE) {
        glDeleteProgram(program);
        throw std::runtime_error("Shader program linking failed:\n" + log);
    }
    return program;
}

std::string ShaderProgram::getShaderInfoLog(GLuint shader)
{
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 0)
        return {};

    std::string log(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetShaderInfoLog(shader, length, &written, log.data());
    log.resize(static_cast<std::size_t>(written));
    return log;
}

std::string ShaderProgram::getProgramInfoLog(GLuint program)
{
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 0)
        return {};

    std::string log(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetProgramInfoLog(program, length, &written, log.data());
    log.resize(static_cast<std::size_t>(written));
    return log;
}
