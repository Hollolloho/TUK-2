#include "general.h"
#include "read_file.h"
#include "readObj.h"

#include <cmath>
#include <cstddef>
#include <exception>
#include <random>
#include <vector>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const char* vertexShaderPath = "GLSL_Pratice/Pratice_29/Pratice29.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_29/Pratice29.frag";
const float floorHalf = 3.4f;
const float snowTop = 4.5f;
const int snowCount = 280;
const glm::vec3 camPos(0.f, 4.5f, 10.5f);
const glm::vec3 orbitCenter(0.f, 1.32f, 0.f);

struct Vertex
{
	glm::vec3 pos;
	glm::vec3 normal;
};

struct Mesh
{
	GLint first{};
	GLsizei count{};
};

struct Planet
{
	float size;
	float radius;
	float tilt;
	float angle;
	float speed;
	glm::vec3 color;
	Mesh orbit;
};

struct Snowflake
{
	glm::vec3 pos;
	float speed;
	float size;
};

struct Light
{
	float angle = 0.48f;
	float radius = 3.05f;
	float intensity = 1.25f;
	bool orbitOn = false;

	glm::vec3 Position() const
	{
		return orbitCenter + radius * glm::vec3(cos(angle), 0.78f, sin(angle));
	}
};

Planet planets[]{
	// 크기, 공전 반지름, 기울기(도), 시작 각도(라디안), 속도(라디안/초)
	{ 0.16f, 1.36f, 10.f, 2.5f, 1.4f, { 0.85f, 0.55f, 0.38f } },
	{ 0.23f, 1.98f, -16.f, 0.65f, 0.97f, { 1.f, 0.76f, 0.29f } },
	{ 0.31f, 2.67f, 21.f, 4.7f, 0.70f, { 0.24f, 0.58f, 1.f } },
};

vector<Vertex> vertices;
vector<Snowflake> snowflakes;
mt19937 randomEngine{ random_device{}() };
bool snowOn = false;
Light light;

Mesh cube, pyramid, sphere;
GLuint vao{}, vbo{}, shaderProgramID{};
GLint modelLocation{}, viewProjectionLocation{}, colorLocation{};
GLint lightPosLocation{}, lightIntensityLocation{}, viewPosLocation{}, unlitLocation{};
glm::mat4 projection(1.f);
const glm::mat4 view = glm::lookAt(camPos, glm::vec3(0.f, 1.05f, 0.f), glm::vec3(0.f, 1.f, 0.f));

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
GLuint MakeShaderProgram();
bool InitVertex();
void InitVertexBuffer();
void StartAnime(float elapsedTime);
void DrawScene();

int main()
{
	if (!glfwInit())
	{
		cerr << "GLFW initialization failed\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SAMPLES, 4);
	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 29", nullptr, nullptr);
	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	glEnable(GL_DEPTH_TEST);
	glfwSetKeyCallback(window, keyCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
	int width{}, height{};
	glfwGetFramebufferSize(window, &width, &height);
	framebufferSizeCallback(window, width, height);

	shaderProgramID = MakeShaderProgram();
	if (shaderProgramID == 0 || !InitVertex())
	{
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	modelLocation = glGetUniformLocation(shaderProgramID, "model");
	viewProjectionLocation = glGetUniformLocation(shaderProgramID, "viewProjection");
	colorLocation = glGetUniformLocation(shaderProgramID, "objectColor");
	lightPosLocation = glGetUniformLocation(shaderProgramID, "lightPos");
	lightIntensityLocation = glGetUniformLocation(shaderProgramID, "lightIntensity");
	viewPosLocation = glGetUniformLocation(shaderProgramID, "viewPos");
	unlitLocation = glGetUniformLocation(shaderProgramID, "unlit");
	InitVertexBuffer();

	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		const double currentTime = glfwGetTime();
		const float elapsedTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(elapsedTime);
		DrawScene();
		glfwSwapBuffers(window);
	}

	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

// ===== 셰이더 파일 읽기 / 컴파일 / 연결 =====

GLuint CompileShader(GLenum shaderType, const string& filePath)
{
	string shaderSource;
	try
	{
		shaderSource = filetobuf(filePath);
	}
	catch (const exception& error)
	{
		cerr << error.what() << '\n';
		return 0;
	}

	const char* source = shaderSource.c_str();
	const GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint success{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		GLchar errorLog[512]{};
		glGetShaderInfoLog(shader, sizeof(errorLog), nullptr, errorLog);
		cerr << "Shader compilation failed: " << filePath << '\n' << errorLog << '\n';
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

GLuint MakeShaderProgram()
{
	const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexShaderPath);
	const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath);
	if (vertexShader == 0 || fragmentShader == 0)
	{
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		return 0;
	}

	const GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);
	glLinkProgram(program);
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	GLint success{};
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		GLchar errorLog[512]{};
		glGetProgramInfoLog(program, sizeof(errorLog), nullptr, errorLog);
		cerr << "Shader program link failed\n" << errorLog << '\n';
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

// ===== 정점 생성 / 업로드 =====

bool LoadObj(const string& path, Mesh& mesh)
{
	vector<ObjVertex> positions;
	vector<ObjTexture> textures;
	vector<ObjNormal> normals;
	vector<ObjFace> faces;
	int faceCount{};
	string error;
	if (!Parsing_OBJ(path, positions, textures, normals, faces, faceCount, &error))
	{
		cerr << error << '\n';
		return false;
	}

	mesh.first = static_cast<GLint>(vertices.size());
	for (const ObjFace& face : faces)
	{
		// 사각형도 첫 정점을 공유하는 삼각형 두 개로 저장한다.
		for (size_t i = 1; i + 1 < face.points.size(); ++i)
		{
			const ObjFacePoint points[]{ face.points[0], face.points[i], face.points[i + 1] };
			for (const ObjFacePoint& point : points)
			{
				if (point.normal_idx < 0)
				{
					cerr << "Missing normal in " << path << '\n';
					return false;
				}
				const ObjVertex& p = positions[point.vertex_idx];
				const ObjNormal& n = normals[point.normal_idx];
				vertices.push_back({ { p.x, p.y, p.z }, { n.x, n.y, n.z } });
			}
		}
	}
	mesh.count = static_cast<GLsizei>(vertices.size() - mesh.first);
	return true;
}

void InitSphere()
{
	// Pratice27처럼 위도와 경도로 단위 구를 만든다. 위치 벡터가 곧 법선이다.
	const int latitudeCount = 16;
	const int longitudeCount = 32;
	sphere.first = static_cast<GLint>(vertices.size());
	for (int latitude = 0; latitude < latitudeCount; ++latitude)
	{
		for (int longitude = 0; longitude < longitudeCount; ++longitude)
		{
			glm::vec3 points[4];
			for (int i = 0; i < 4; ++i)
			{
				const float phi = glm::pi<float>() * (latitude + i / 2) / latitudeCount;
				const float theta = glm::two_pi<float>() * (longitude + i % 2) / longitudeCount;
				points[i] = { sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta) };
			}
			const int indices[]{ 0, 2, 1, 1, 2, 3 };
			for (int i = 0; i < 6; ++i)
			{
				if ((latitude == 0 && i < 3) || (latitude == latitudeCount - 1 && i >= 3))
					continue;
				const glm::vec3& p = points[indices[i]];
				vertices.push_back({ p, p });
			}
		}
	}
	sphere.count = static_cast<GLsizei>(vertices.size() - sphere.first);
}

glm::vec3 OrbitPosition(const Planet& planet, float angle)
{
	glm::vec3 offset = planet.radius * glm::vec3(cos(angle), 0.f, sin(angle));
	return orbitCenter + glm::rotateZ(offset, glm::radians(planet.tilt));
}

bool InitVertex()
{
	if (!LoadObj("model/test/cube.obj", cube) || !LoadObj("model/test/pyramid.obj", pyramid))
		return false;
	InitSphere();

	for (Planet& planet : planets)
	{
		const int segments = 96;
		planet.orbit = { static_cast<GLint>(vertices.size()), segments };
		for (int i = 0; i < segments; ++i)
		{
			const float angle = glm::two_pi<float>() * i / segments;
			vertices.push_back({ OrbitPosition(planet, angle), { 0.f, 1.f, 0.f } });
		}
	}
	return true;
}

void InitVertexBuffer()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

	const GLint position = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint normal = glGetAttribLocation(shaderProgramID, "aNormal");
	glVertexAttribPointer(position, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, pos)));
	glEnableVertexAttribArray(position);
	glVertexAttribPointer(normal, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, normal)));
	glEnableVertexAttribArray(normal);
	glBindVertexArray(0);
}

// ===== 애니메이션 / 그리기 =====

float RandomFloat(float minValue, float maxValue)
{
	return uniform_real_distribution<float>(minValue, maxValue)(randomEngine);
}

void ResetSnowflake(Snowflake& flake, float height)
{
	flake.pos = { RandomFloat(-floorHalf, floorHalf), height, RandomFloat(-floorHalf, floorHalf) };
	flake.speed = RandomFloat(0.7f, 2.f);
	flake.size = RandomFloat(0.014f, 0.032f);
}

void StartAnime(float elapsedTime)
{
	for (Planet& planet : planets)
		planet.angle = glm::mod(planet.angle + planet.speed * elapsedTime, glm::two_pi<float>());

	if (light.orbitOn)
		light.angle = glm::mod(light.angle + 0.9f * elapsedTime, glm::two_pi<float>());

	if (!snowOn)
		return;
	for (Snowflake& flake : snowflakes)
	{
		// 큐브의 아래쪽이 바닥(y = 0)에 닿으면 같은 눈을 위에서 다시 떨어뜨린다.
		flake.pos.y -= flake.speed * elapsedTime;
		if (flake.pos.y <= flake.size)
			ResetSnowflake(flake, snowTop);
	}
}

void DrawVertices(const Mesh& mesh, const glm::mat4& model, const glm::vec3& color,
	bool unlit = false, GLenum mode = GL_TRIANGLES)
{
	glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glUniform1i(unlitLocation, unlit);
	glDrawArrays(mode, mesh.first, mesh.count);
}

glm::mat4 TranslateScale(const glm::vec3& pos, const glm::vec3& scale)
{
	return glm::scale(glm::translate(glm::mat4(1.f), pos), scale);
}

void DrawScene()
{
	glClearColor(0.025f, 0.035f, 0.065f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);

	const glm::mat4 viewProjection = projection * view;
	const glm::vec3 lightPos = light.Position();
	glUniformMatrix4fv(viewProjectionLocation, 1, GL_FALSE, glm::value_ptr(viewProjection));
	glUniform3fv(lightPosLocation, 1, glm::value_ptr(lightPos));
	glUniform3fv(viewPosLocation, 1, glm::value_ptr(camPos));
	glUniform1f(lightIntensityLocation, light.intensity);

	DrawVertices(cube, TranslateScale({ 0.f, -0.08f, 0.f }, { floorHalf, 0.08f, floorHalf }),
		{ 0.42f, 0.47f, 0.55f });
	DrawVertices(pyramid, TranslateScale({ 0.f, 0.66f, 0.f }, { 0.74f, 0.66f, 0.74f }),
		{ 0.08f, 0.76f, 0.81f });

	for (const Planet& planet : planets)
	{
		DrawVertices(planet.orbit, glm::mat4(1.f), planet.color * 0.42f, true, GL_LINE_LOOP);
		DrawVertices(sphere, TranslateScale(OrbitPosition(planet, planet.angle), glm::vec3(planet.size)),
			planet.color);
	}

	DrawVertices(sphere, TranslateScale(lightPos, glm::vec3(0.14f)), { 1.f, 0.92f, 0.62f }, true);
	for (const Snowflake& flake : snowflakes)
		DrawVertices(cube, TranslateScale(flake.pos, glm::vec3(flake.size)), { 0.90f, 0.95f, 1.f }, true);
}

// ===== 키 입력 / 창 크기 =====

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	if (action != GLFW_PRESS)
		return;

	switch (key)
	{
	case GLFW_KEY_S:
		if (snowflakes.empty())
		{
			snowflakes.resize(snowCount);
			for (Snowflake& flake : snowflakes)
				ResetSnowflake(flake, RandomFloat(0.1f, snowTop));
		}
		snowOn = !snowOn;
		break;
	case GLFW_KEY_R:
		light.orbitOn = !light.orbitOn;
		break;
	case GLFW_KEY_N:
		light.radius = glm::max(0.65f, light.radius - 0.27f);
		break;
	case GLFW_KEY_F:
		light.radius = glm::min(4.2f, light.radius + 0.27f);
		break;
	case GLFW_KEY_EQUAL:
	case GLFW_KEY_KP_ADD:
		light.intensity = glm::min(2.5f, light.intensity + 0.2f);
		break;
	case GLFW_KEY_MINUS:
	case GLFW_KEY_KP_SUBTRACT:
		light.intensity = glm::max(0.15f, light.intensity - 0.2f);
		break;
	case GLFW_KEY_Q:
	case GLFW_KEY_ESCAPE:
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		break;
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
	if (width > 0 && height > 0)
		projection = glm::perspective(glm::radians(43.f), static_cast<float>(width) / height, 0.1f, 35.f);
}
