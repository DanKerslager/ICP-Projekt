#version 460 core

layout (location = 0) in vec3 attribute_Position;

uniform mat4 uP_m = mat4(1.0);
uniform mat4 uV_m = mat4(1.0);
uniform mat4 uM_m = mat4(1.0);

layout (location = 1) in vec3 attribute_Normal;

out vec3 vViewPosition;
out vec3 vViewNormal;

void main()
{
    mat4 model_view = uV_m * uM_m;
    vec4 view_position = model_view * vec4(attribute_Position, 1.0);
    vViewPosition = view_position.xyz;
    vViewNormal = mat3(transpose(inverse(model_view))) * attribute_Normal;
    gl_Position = uP_m * view_position;
}
