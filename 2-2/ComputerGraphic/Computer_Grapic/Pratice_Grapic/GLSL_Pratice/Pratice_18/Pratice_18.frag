#version 330 core

in vec3 acolor;
out vec4 aFrag;
uniform vec3 uColor; // 같은 구 정점에 중심 구/행성/달의 색을 각각 적용한다.

void main()
{
	aFrag = vec4(acolor * uColor, 1.0);
}
