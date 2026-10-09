#version 330 core

in vec3 acolor;
out vec4 aFrag;

void main()
{
	aFrag = vec4(acolor, 1.0f);
}