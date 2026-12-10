#version 460 core

uniform vec4 uniform_Color;
out vec4 FragColor;

void main()
{
    float x = gl_FragCoord.x / 800.0;
    FragColor = uniform_Color * vec4(x, 1.0 - x, 0.5, 1.0);
}
