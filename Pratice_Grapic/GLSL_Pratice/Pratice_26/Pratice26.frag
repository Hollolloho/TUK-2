#version 330 core

in vec3 acolor;
in vec3 fragPos;
in vec3 Normal;
out vec4 aFrag;

uniform vec3 lightColor;
uniform vec3 lightPos;
uniform bool drawLightMarker;

void main()
{
	// 좌표축은 법선이 없으므로 정점 색으로 그린다.

	float normalLength = length(Normal);

	if (normalLength == 0.0)
	{
		aFrag = vec4(acolor, 1.0);
		return;
	}

	if (drawLightMarker)
	{
		float gray = 0.28 + 0.24 * abs(Normal.z) / normalLength;
		aFrag = vec4(vec3(gray), 1.0);
		return;
	}

	vec3 toLight = lightPos - fragPos;
	vec3 lightDirection = toLight / max(length(toLight), 0.0001);
	float diffuse = max(dot(Normal / normalLength, lightDirection), 0.0);

	const float ambient = 0.30;

	vec3 lighting = vec3(ambient) + (1.0 - ambient) * diffuse * lightColor;

	aFrag = vec4(acolor * lighting, 1.0);
}
