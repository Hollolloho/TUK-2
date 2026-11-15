#version 330 core

layout(location = 0) in vec3 position;

uniform mat4 model;
uniform mat4 projection;

out vec3 fragPos;
out vec3 normal;

void main()
{
	vec4 worldPosition = model * vec4(position, 1.0);
	fragPos = worldPosition.xyz;
	// 모델에는 이동과 균일 크기 조절만 적용한다.
	normal = position;
	gl_Position = projection * worldPosition;
}
