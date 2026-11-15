#version 330 core

in vec3 fragPos;
in vec3 normal;
out vec4 fragColor;

uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform bool isLightMarker;

void main()
{
	if (isLightMarker)
	{
		fragColor = vec4(objectColor, 1.0);
		return;
	}

	vec3 N = normalize(normal);
	vec3 L = normalize(lightPos - fragPos);
	float diffuse = max(dot(N, L), 0.0);
	vec3 V = vec3(0.0, 0.0, 1.0);
	float specular = 0.0;
	if (diffuse > 0.0)
		specular = pow(max(dot(reflect(-L, N), V), 0.0), 32.0);

	vec3 color = objectColor * (vec3(0.08) + 0.78 * diffuse * lightColor)
		+ 0.15 * specular * lightColor;
	fragColor = vec4(color, 1.0);
}
