#version 330 core

in vec3 aPosition;
in vec2 aTexCoord;

uniform mat4 transform;
out vec2 uv;

void main()
{
	gl_Position = transform * vec4(aPosition, 1.0);
	uv = aTexCoord;
}
