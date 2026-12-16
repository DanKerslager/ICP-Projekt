#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 model;
uniform mat4 view_projection;
uniform mat3 normal_matrix;

out vec3 world_normal;

void main()
{
    world_normal = normal_matrix * normal;
    gl_Position = view_projection * model * vec4(position, 1.0);
}
