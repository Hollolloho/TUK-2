#version 330 core

in vec3 acolor;
out vec4 aFrag;

void main()
{
	// vec4(색, 1.0)은 RGB에 알파 1(완전 불투명)을 붙인다.
	aFrag = vec4(acolor, 1.0);
}
