#version 330 core

in vec3 aPosition;
uniform mat4 uTransform;
uniform vec3 uColor;

out vec3 vertexColor;

void main()
{
	gl_Position = uTransform * vec4(aPosition, 1.0);
	vertexColor = uColor;
}
