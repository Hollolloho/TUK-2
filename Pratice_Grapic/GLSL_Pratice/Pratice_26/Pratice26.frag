#version 330 core

in vec3 acolor;
out vec4 aFrag;

uniform vec3 lightColor;

void main()
{
	float ambientStrength = 1.f;

	vec3 ambient = ambientStrength * lightColor;

	vec3 result = ambient * acolor;

	aFrag = vec4(result, 1.f);
}
