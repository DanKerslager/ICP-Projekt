#version 460 core

uniform vec4 uniform_Color;
uniform mat4 uV_m = mat4(1.0);
uniform vec3 uLightDirection = vec3(-0.45, -0.75, -0.65);
uniform vec3 uAmbientColor = vec3(0.12);
uniform vec3 uDiffuseColor = vec3(0.9);
uniform vec3 uSpecularColor = vec3(0.35);
uniform float uShininess = 32.0;

in vec3 vViewPosition;
in vec3 vViewNormal;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(vViewNormal);
    vec3 light_direction = normalize(mat3(uV_m) * -uLightDirection);
    vec3 view_direction = normalize(-vViewPosition);

    float diffuse = max(dot(normal, light_direction), 0.0);
    float specular = diffuse > 0.0
        ? pow(max(dot(reflect(-light_direction, normal), view_direction), 0.0), uShininess)
        : 0.0;

    vec3 ambient_component = uAmbientColor * uniform_Color.rgb;
    vec3 diffuse_component = uDiffuseColor * diffuse * uniform_Color.rgb;
    vec3 specular_component = uSpecularColor * specular;
    FragColor = vec4(ambient_component + diffuse_component + specular_component,
                     uniform_Color.a);
}
