#version 330 core

in vec2 aPosition;
in vec3 aColor;

out vec3 vertexColor;

void main()
{
	gl_Position = vec4(aPosition, 0.0, 1.0);
	vertexColor = aColor;
	
}
