#version 330 core

in vec3 vertexColor;
out vec4 FragColor;

uniform bool uSelected;
uniform float uAlpha = 1.0;

void main()
{
    vec3 color = vertexColor;
    if (uSelected)
        color = mix(color, vec3(1.0, 1.0, 0.0), 0.6);

    FragColor = vec4(color, uAlpha);
}
