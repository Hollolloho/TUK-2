#include "general.h"
#include "read_file.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace
{
const char* vertexShaderPath = "GLSL_Pratice/Pratice_27/Pratice27.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_27/Pratice27.frag";
constexpr float rotationSpeed = 60.f; // Degrees per second.

struct Sphere
{
	glm::vec3 position;
	float radius;
	glm::vec3 color;
};

struct LightPalette
{
	const std::array<glm::vec3, 3> colors{{
		{ 1.f, 1.f, 1.f },
		{ 1.f, 0.55f, 0.22f },
		{ 0.28f, 0.65f, 1.f },
	}};
	std::size_t index = 0;
};

struct Light
{
	glm::vec3 lightPos{ 0.12f, 0.10f, 3.8f };
	LightPalette palette;
	glm::vec3 lightColor = palette.colors.front();
	float orbitAngle = 0.f;
	int orbitDirection = 0;
	float size = 0.035f;
	glm::mat4 model{ 1.f };
};

const Sphere spheres[] {
	{ {  0.00f, 0.f, 0.f }, 0.52f, { 1.f, 0.f, 0.f } },
	{ { -2.08f, 0.f, 0.f }, 0.34f, { 0.f, 1.f, 0.f } },
	{ { -3.12f, 0.f, 0.f }, 0.24f, { 0.f, 0.f, 1.f } },
};
Light light;
glm::mat4 projection(1.f);

GLuint CompileShader(GLenum type, const char* path)
{
	std::string source;
	try
	{
		source = filetobuf(path);
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 0;
	}

	const GLuint shader = glCreateShader(type);
	const char* code = source.c_str();
	glShaderSource(shader, 1, &code, nullptr);
	glCompileShader(shader);
	GLint compiled{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
	if (compiled)
		return shader;

	char log[512]{};
	glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
	std::cerr << path << '\n' << log << '\n';
	glDeleteShader(shader);
	return 0;
}

GLuint MakeShaderProgram()
{
	const GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexShaderPath);
	if (vertex == 0)
		return 0;
	const GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath);
	if (fragment == 0)
	{
		glDeleteShader(vertex);
		return 0;
	}

	const GLuint program = glCreateProgram();
	glAttachShader(program, vertex);
	glAttachShader(program, fragment);
	glLinkProgram(program);
	glDeleteShader(vertex);
	glDeleteShader(fragment);
	GLint linked{};
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (linked)
		return program;

	char log[512]{};
	glGetProgramInfoLog(program, sizeof(log), nullptr, log);
	std::cerr << "Shader program link failed\n" << log << '\n';
	glDeleteProgram(program);
	return 0;
}

std::vector<glm::vec3> InitSphere()
{
	// Use the latitude-longitude mesh from Practice 18. Unit sphere positions are outward normals.
	constexpr int latitudeCount = 16;
	constexpr int longitudeCount = 32;
	std::vector<glm::vec3> vertices;
	for (int latitude = 0; latitude < latitudeCount; ++latitude)
	{
		const float phi[] { glm::radians(latitude * 180.f / latitudeCount),
			glm::radians((latitude + 1) * 180.f / latitudeCount) };
		for (int longitude = 0; longitude < longitudeCount; ++longitude)
		{
			const float theta[] { glm::radians(longitude * 360.f / longitudeCount),
				glm::radians((longitude + 1) * 360.f / longitudeCount) };
			glm::vec3 points[4];
			for (int i = 0; i < 4; ++i)
			{
				const float p = phi[i / 2];
				const float t = theta[i % 2];
				points[i] = { std::sin(p) * std::cos(t), std::cos(p), std::sin(p) * std::sin(t) };
			}
			const int indices[] { 0, 2, 1, 1, 2, 3 };
			for (int i = 0; i < 6; ++i)
			{
				if ((latitude == 0 && i < 3) || (latitude == latitudeCount - 1 && i >= 3))
					continue;
				vertices.push_back(points[indices[i]]);
			}
		}
	}
	return vertices;
}

void KeyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS)
		return;

	if (key == GLFW_KEY_Q)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	else if (key == GLFW_KEY_C)
	{
		LightPalette& palette = light.palette;
		palette.index = (palette.index + 1) % palette.colors.size();
		light.lightColor = palette.colors[palette.index];
	}
	else if (key == GLFW_KEY_R)
	{
		if ((mods & GLFW_MOD_SHIFT) != 0)
		{
			light.orbitDirection = -1;
		}
		else
		{
			light.orbitDirection = 1;
		}
	}
}

void FramebufferSizeCallback(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
	if (width <= 0 || height <= 0)
		return;

	const float aspect = static_cast<float>(width) / static_cast<float>(height);
	const float halfHeight = glm::max(2.4f, 4.f / aspect);
	const float halfWidth = halfHeight * aspect;
	projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, -6.f, 6.f);
}

void OrbitLight(float elapsedTime)
{
	light.orbitAngle += light.orbitDirection * rotationSpeed * elapsedTime;

	const glm::vec3& center = spheres[0].position;
	glm::mat4 orbitTransform = glm::translate(glm::mat4(1.f), center);
	orbitTransform = glm::rotate(orbitTransform, glm::radians(light.orbitAngle), glm::vec3(0.f, 1.f, 0.f));
	orbitTransform = glm::translate(orbitTransform, -center);
	light.model = orbitTransform * light.model;
}

void StartAnime(float elapsedTime)
{
	const glm::mat4 lightTranslation = glm::translate(glm::mat4(1.f), light.lightPos);
	light.model = glm::scale(lightTranslation, glm::vec3(light.size));
	if (light.orbitDirection != 0)
		OrbitLight(elapsedTime);
}

void DrawScene(GLuint program, GLuint sphereVao, GLsizei vertexCount)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(program);
	glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
	const glm::vec3 worldLightPos{ light.model[3] };
	glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(worldLightPos));
	glUniform3fv(glGetUniformLocation(program, "lightColor"), 1, glm::value_ptr(light.lightColor));
	const GLint modelLocation = glGetUniformLocation(program, "model");
	const GLint colorLocation = glGetUniformLocation(program, "objectColor");
	const GLint markerLocation = glGetUniformLocation(program, "isLightMarker");

	glBindVertexArray(sphereVao);
	auto drawSphere = [&](const glm::mat4& model, const glm::vec3& color, bool isLightMarker) {
		glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
		glUniform3fv(colorLocation, 1, glm::value_ptr(color));
		glUniform1i(markerLocation, isLightMarker);
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
	};
	for (const Sphere& sphere : spheres)
	{
		const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.f), sphere.position),
			glm::vec3(sphere.radius));
		drawSphere(model, sphere.color, false);
	}
	drawSphere(light.model, light.lightColor, true);
	glBindVertexArray(0);
}
}

int main()
{
	if (!glfwInit())
	{
		std::cerr << "GLFW initialization failed\n";
		return 1;
	}
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(1200, 720, "Pratice27", nullptr, nullptr);
	if (!window)
	{
		std::cerr << "Window creation failed\n";
		glfwTerminate();
		return 1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		std::cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return 1;
	}
	const GLuint program = MakeShaderProgram();
	if (program == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return 1;
	}

	const auto vertices = InitSphere();
	GLuint vao{}, vbo{};
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
	const GLint positionAttribute = glGetAttribLocation(program, "aPosition");
	glVertexAttribPointer(positionAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(positionAttribute);
	glBindVertexArray(0);

	int width{}, height{};
	glfwGetFramebufferSize(window, &width, &height);
	FramebufferSizeCallback(window, width, height);
	glfwSetKeyCallback(window, KeyCallback);
	glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
	glEnable(GL_DEPTH_TEST);
	glClearColor(0.f, 0.f, 0.f, 1.f);

	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		const double currentTime = glfwGetTime();
		const float elapsedTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(elapsedTime);
		DrawScene(program, vao, static_cast<GLsizei>(vertices.size()));
		glfwSwapBuffers(window);
	}

	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(program);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
