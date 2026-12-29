#version 330 core

in vec3 aPosition;

uniform mat4 model;
uniform mat4 projection;

out vec3 fragPos;
out vec3 normal;

void main()
{
	vec4 worldPosition = model * vec4(aPosition, 1.0);
	fragPos = worldPosition.xyz;
	// 모델에는 이동과 균일 크기 조절만 적용한다.
	normal = aPosition;
	gl_Position = projection * worldPosition;
}
