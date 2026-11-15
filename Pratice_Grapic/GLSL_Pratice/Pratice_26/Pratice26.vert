#version 330 core

in vec3 aPosition;
in vec3 aColor;
in vec3 aNormal;

uniform mat4 uTransform; // C++에서 전달하는 크기/회전/투영 행렬.
uniform mat4 inverseTransform;

out vec3 acolor; // 다음 단계인 fragment shader에 정점의 색을 전달한다.
out vec3 fragPos;
out vec3 Normal;

void main()
{
	// 위치에 w=1을 붙여 4x4 행렬과 곱할 수 있는 동차 좌표로 만든다.
	vec4 pos = vec4(aPosition, 1.f);
	gl_Position = uTransform * pos;
	acolor = aColor;

	mat4 model = inverseTransform * uTransform;
	fragPos = vec3(model * pos);
    Normal = transpose(inverse(mat3(model))) * aNormal;
}
