#version 330 core

in vec3 vertexColor;
out vec4 FragColor;

uniform bool uSelected;

void main()
{
	vec3 color = vertexColor;

	if (uSelected)
	{
		color = mix(color, vec3(1.0, 1.0, 0.0), 0.6);
	}

	FragColor = vec4(color, 1.0);
}
