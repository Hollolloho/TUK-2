#version 330 core

in vec3 aPosition;
in vec3 aNormal;

uniform mat4 model;
uniform mat4 viewProjection;

out vec3 fragPos;
out vec3 normal;

void main()
{
	vec4 worldPos = model * vec4(aPosition, 1.0);
	fragPos = worldPos.xyz;
	// 바닥처럼 축별 크기가 다르면 법선에 역전치 행렬을 사용한다.
	normal = mat3(transpose(inverse(model))) * aNormal;
	gl_Position = viewProjection * worldPos;
}
