#version 460 core

in vec3 world_normal;

uniform vec4 color;
uniform vec3 light_direction; // toward the light, normalized

out vec4 frag_color;

void main()
{
    // ambient + diffuse (Lambert)
    float diffuse = max(dot(normalize(world_normal), light_direction), 0.0);
    frag_color = vec4(color.rgb * (0.3 + 0.7 * diffuse), color.a);
}
