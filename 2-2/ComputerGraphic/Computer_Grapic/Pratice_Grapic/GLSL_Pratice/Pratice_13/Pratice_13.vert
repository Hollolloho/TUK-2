#version 330 core

in vec3 aPosition;
in vec3 aColor;
uniform mat4 uTransform; // C++에서 전달하는 크기/회전/투영 행렬.
out vec3 acolor; // 다음 단계인 fragment shader에 정점의 색을 전달한다.

void main()
{
	// 위치에 w=1을 붙여 4x4 행렬과 곱할 수 있는 동차 좌표로 만든다.
	gl_Position = uTransform * vec4(aPosition, 1.0);
	acolor = aColor;
}
