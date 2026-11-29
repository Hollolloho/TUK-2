#version 330 core

in vec3 fragPos;
in vec3 normal;
out vec4 fragColor;

uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform float lightIntensity;
uniform bool unlit;

void main()
{
	if (unlit)
	{
		fragColor = vec4(objectColor, 1.0);
		return;
	}

	vec3 N = normalize(normal);
	vec3 toLight = lightPos - fragPos;
	vec3 L = normalize(toLight);
	vec3 V = normalize(viewPos - fragPos);
	float diffuse = max(dot(N, L), 0.0);
	float specular = 0.0;
	if (diffuse > 0.0)
		specular = pow(max(dot(reflect(-L, N), V), 0.0), 24.0);

	float strength = lightIntensity / (1.0 + 0.045 * dot(toLight, toLight));
	vec3 color = objectColor * (0.23 + 0.82 * diffuse * strength) + 0.20 * specular * strength;
	fragColor = vec4(color, 1.0);
}
