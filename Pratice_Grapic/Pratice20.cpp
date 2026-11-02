#include "general.h"
#include "read_file.h"
#include "readObj.h"

#include <exception>
#include <cmath>
#include <string>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 실습에 맞게 변경할 설정 =====

const int windowWidth = 1200;
const int windowHeight = 800;
const char* vertexShaderPath = "GLSL_Pratice/Base/Base.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Base/Base.frag";
const char* cubePath = "model/test/cube.obj";

// OBJ 하나를 읽어 여러 객체에서 공유한다.
struct Mesh
{
	GLuint vao{};
	GLuint vbo{};
	GLsizei count{};

	bool LoadObj(const string& path);
	void Draw(const glm::mat4& transform, const glm::vec3& color) const;
	void Clear();
};

struct Conveyor
{
	float distance = 0.f;
	bool moving = false;

	void Update(float deltaTime);
	void Draw(const glm::mat4& scene, const Mesh& mesh) const;
};

struct Box
{
	float distance = 0.f;
	int number = 1;
	glm::vec3 color{ 1.f, 0.f, 0.f };

	glm::mat4 GetTransform(const glm::mat4& scene) const;
	void Update(float deltaTime);
	void Draw(const glm::mat4& scene, const Mesh& mesh) const;
};

Mesh cube;
Conveyor conveyor;
Box boxes[5];
const float beltSpeed = 1.f;
const float cornerCut = 0.5f;
const float straightLength = 5.f - cornerCut;
const float cornerLength = cornerCut * sqrt(2.f);
const float pathLength = straightLength * 2.f + cornerLength;

glm::vec3 camPos(8.f, 8.f, 11.f);
glm::vec3 camTarget(0.f, 0.f, 0.f);
glm::vec3 camUp(0.f, 1.f, 0.f);
glm::mat4 projection(1.f);
float aspect = 1.f;
bool perspective = true;
glm::vec2 mousePos(0.f);

GLuint shaderProgramID{};
GLint positionLocation = -1;
GLint transformLocation = -1;
GLint colorLocation = -1;

// ===== 함수 선언 =====

void UpdateProjection();
glm::mat4 SceneTransform();
void CameraOrbit(float angle);
void ResetScene();
void DrawFloor(const glm::mat4& scene);
void DrawScene();
void StartAnime(float deltaTime);
void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
GLuint MakeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& path);

// ===== 창 생성과 메인 루프 =====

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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 20", nullptr, nullptr);
	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glfwSetKeyCallback(window, keyCallback);
	glfwSetMouseButtonCallback(window, mouseButtonCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);

	int width{}, height{};
	glfwGetFramebufferSize(window, &width, &height);
	framebufferSizeCallback(window, width, height);

	shaderProgramID = MakeShaderProgram();
	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}
	positionLocation = glGetAttribLocation(shaderProgramID, "aPosition");
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	colorLocation = glGetUniformLocation(shaderProgramID, "uColor");
	if (positionLocation == -1 || transformLocation == -1 || colorLocation == -1)
	{
		cerr << "Shader inputs or uniforms not found\n";
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	// 다른 OBJ가 필요하면 Mesh를 추가하고 같은 방법으로 LoadObj를 호출한다.
	if (!cube.LoadObj(cubePath))
	{
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	ResetScene();
	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		double currentTime = glfwGetTime();
		float deltaTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(deltaTime);
		DrawScene();
		glfwSwapBuffers(window);
	}

	// 추가로 불러온 Mesh도 창을 닫기 전에 Clear한다.
	cube.Clear();
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

// ===== OBJ 읽기 =====

bool Mesh::LoadObj(const string& path)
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

	vector<glm::vec3> vertices;

	for (const ObjFace& face : faces)
	{
		// 다각형 면을 삼각형으로 나눈다. 볼록한 면에 사용하는 방식이다.
		for (size_t i = 1; i + 1 < face.points.size(); ++i)
		{
			const ObjFacePoint points[] = { face.points[0], face.points[i], face.points[i + 1] };
			for (const ObjFacePoint& point : points)
			{
				const ObjVertex& vertex = positions[point.vertex_idx];
				vertices.push_back(glm::vec3(vertex.x, vertex.y, vertex.z));
			}
		}
	}
	if (vertices.empty())
	{
		cerr << "No faces in OBJ: " << path << '\n';
		return false;
	}

	Clear();
	count = static_cast<GLsizei>(vertices.size());
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(static_cast<GLuint>(positionLocation), 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(static_cast<GLuint>(positionLocation));
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	return true;
}

void Mesh::Clear()
{
	if (vbo != 0)
	{
		glDeleteBuffers(1, &vbo);
	}
	if (vao != 0)
	{
		glDeleteVertexArrays(1, &vao);
	}
	vao = 0;
	vbo = 0;
	count = 0;
}

// ===== 변환행렬 =====

glm::mat4 SceneTransform()
{
	glm::mat4 view = glm::lookAt(camPos, camTarget, camUp);
	return projection * view;
}

void UpdateProjection()
{
	if (perspective)
	{
		projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 100.f);
	}
	else
	{
		projection = glm::ortho(-7.f * aspect, 7.f * aspect, -7.f, 7.f, 0.1f, 100.f);
	}
}

void CameraOrbit(float angle)
{
	glm::mat4 turn = glm::rotate(glm::mat4(1.f), glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	camPos = camTarget + glm::vec3(turn * glm::vec4(camPos - camTarget, 0.f));
}

// ===== 업데이트 =====

void Conveyor::Update(float deltaTime)
{
	if (moving)
	{
		// fmod는 실수의 나머지
		distance = fmod(distance + beltSpeed * deltaTime, pathLength);
	}
}

void Box::Update(float deltaTime)
{
	if (conveyor.moving)
	{
		distance = fmod(distance + beltSpeed * deltaTime, pathLength);
	}
}

void StartAnime(float deltaTime)
{
	conveyor.Update(deltaTime);
	for (Box& box : boxes)
	{
		box.Update(deltaTime);
	}
}

// ===== 그리기 =====

void Mesh::Draw(const glm::mat4& transform, const glm::vec3& color) const
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, count);
	glBindVertexArray(0);
}

// 코너의 짧은 대각선 구간을 거쳐 0도, 45도, 90도 순서로 꺾인다.
glm::mat4 BeltTransform(const glm::mat4& scene, float distance, float height)
{
	glm::mat4 model = scene;
	if (distance < straightLength)
	{
		model = glm::translate(model, glm::vec3(-2.f, height, 3.f - distance));
	}
	else if (distance < straightLength + cornerLength)
	{
		float offset = (distance - straightLength) / sqrt(2.f);
		model = glm::translate(model, glm::vec3(-2.f + offset, height, -2.f + cornerCut - offset));
		model = glm::rotate(model, glm::radians(-45.f), glm::vec3(0.f, 1.f, 0.f));
	}
	else
	{
		float offset = distance - straightLength - cornerLength;
		model = glm::translate(model, glm::vec3(-2.f + cornerCut + offset, height, -2.f));
		model = glm::rotate(model, glm::radians(-90.f), glm::vec3(0.f, 1.f, 0.f));
	}
	return model;
}

void DrawCube(const glm::mat4& scene, glm::vec3 pos, glm::vec3 size, glm::vec3 color)
{
	glm::mat4 model = glm::translate(scene, pos);
	model = glm::scale(model, size);
	cube.Draw(model, color);
}

glm::mat4 Box::GetTransform(const glm::mat4& scene) const
{
	return BeltTransform(scene, distance, 0.9f);
}

void Box::Draw(const glm::mat4& scene, const Mesh& mesh) const
{
	glm::mat4 model = GetTransform(scene);
	mesh.Draw(glm::scale(model, glm::vec3(0.25f)), color);

	// 윗면에 작은 막대를 조합해 상자 번호를 표시한다.
	const bool digits[5][7] = {
		{ false, true, true, false, false, false, false },
		{ true, true, false, true, true, false, true },
		{ true, true, true, true, false, false, true },
		{ false, true, true, false, false, true, true },
		{ true, false, true, true, false, true, true }
	};
	const glm::vec3 pos[7] = {
		{ 0.f, 0.253f, -0.13f }, { 0.10f, 0.253f, -0.065f },
		{ 0.10f, 0.253f, 0.065f }, { 0.f, 0.253f, 0.13f },
		{ -0.10f, 0.253f, 0.065f }, { -0.10f, 0.253f, -0.065f },
		{ 0.f, 0.253f, 0.f }
	};
	for (int i = 0; i < 7; ++i)
	{
		if (digits[number - 1][i])
		{
			glm::vec3 size(0.075f, 0.004f, 0.012f);
			if (i == 1 || i == 2 || i == 4 || i == 5)
			{
				size = glm::vec3(0.012f, 0.004f, 0.055f);
			}
			DrawCube(model, pos[i], size, glm::vec3(0.08f));
		}
	}
}

void Conveyor::Draw(const glm::mat4& scene, const Mesh&) const
{
	glm::vec3 beltColor(0.25f, 0.26f, 0.28f);
	DrawCube(scene, glm::vec3(-2.f, 0.6f, 0.5f), glm::vec3(0.65f, 0.05f, 3.15f), beltColor);
	DrawCube(scene, glm::vec3(0.5f, 0.6f, -2.f), glm::vec3(3.15f, 0.05f, 0.65f), beltColor);

	// 벨트 바깥쪽과 안쪽 가장자리를 따라 가드레일을 그린다.
	glm::vec3 railColor(0.8f, 0.65f, 0.1f);
	DrawCube(scene, glm::vec3(-2.65f, 0.74f, 0.5f), glm::vec3(0.04f, 0.09f, 3.15f), railColor);
	DrawCube(scene, glm::vec3(0.5f, 0.74f, -2.65f), glm::vec3(3.15f, 0.09f, 0.04f), railColor);
	DrawCube(scene, glm::vec3(-1.35f, 0.74f, 1.15f), glm::vec3(0.04f, 0.09f, 2.5f), railColor);
	DrawCube(scene, glm::vec3(1.15f, 0.74f, -1.35f), glm::vec3(2.5f, 0.09f, 0.04f), railColor);

	const int stripeCount = 20;
	for (int i = 0; i < stripeCount; ++i)
	{
		float p = fmod(i * pathLength / stripeCount + distance, pathLength);
		glm::mat4 stripe = BeltTransform(scene, p, 0.655f);
		// 대각선 막대의 끝이 안쪽 모서리 밖으로 나오지 않게 한다.
		float halfWidth = (p >= straightLength && p < straightLength + cornerLength) ? 0.56f : 0.6f;
		DrawCube(stripe, glm::vec3(0.f), glm::vec3(halfWidth, 0.006f, 0.025f), glm::vec3(0.1f));
	}
	for (int i = 0; i < 4; ++i)
	{
		glm::mat4 support = BeltTransform(scene, 1.f + i * 2.5f, 0.3f);
		DrawCube(support, glm::vec3(-0.48f, 0.f, 0.f), glm::vec3(0.04f, 0.3f, 0.04f), glm::vec3(0.15f));
		DrawCube(support, glm::vec3(0.48f, 0.f, 0.f), glm::vec3(0.04f, 0.3f, 0.04f), glm::vec3(0.15f));
	}
}

void DrawFloor(const glm::mat4& scene)
{
	DrawCube(scene, glm::vec3(0.f, -0.05f, 0.f), glm::vec3(6.f, 0.05f, 6.f), glm::vec3(0.30f, 0.36f, 0.30f));
}

void DrawScene()
{
	glClearColor(0.55f, 0.75f, 0.95f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glm::mat4 scene = SceneTransform();
	DrawFloor(scene);
	conveyor.Draw(scene, cube);
	for (const Box& box : boxes)
	{
		box.Draw(scene, cube);
	}
}

// ===== 초기화와 입력 =====

void ResetScene()
{
	conveyor = Conveyor{};
	const glm::vec3 colors[5] = {
		{ 0.8f, 0.15f, 0.15f }, { 0.15f, 0.35f, 0.85f },
		{ 0.15f, 0.7f, 0.25f }, { 0.9f, 0.7f, 0.1f },
		{ 0.9f, 0.4f, 0.1f }
	};
	for (int i = 0; i < 5; ++i)
	{
		boxes[i].distance = i * pathLength / 5.f;
		boxes[i].number = i + 1;
		boxes[i].color = colors[i];
	}
	camPos = glm::vec3(8.f, 8.f, 11.f);
	camTarget = glm::vec3(0.f, 0.f, 0.f);
	camUp = glm::vec3(0.f, 1.f, 0.f);
	perspective = true;
	UpdateProjection();
}

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT)
	{
		return;
	}
	if (key == GLFW_KEY_B && action == GLFW_PRESS)
	{
		conveyor.moving = !conveyor.moving;
	}
	else if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
	else if (key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT)
	{
		float angle = 3.f;
		if (key == GLFW_KEY_RIGHT)
		{
			angle = -angle;
		}
		CameraOrbit(angle);
	}
	else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD ||
		key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
	{
		glm::vec3 direction = camPos - camTarget;
		float distance = glm::length(direction);
		float step = 0.5f;
		if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
		{
			step = -step;
		}
		distance = glm::clamp(distance + step, 2.f, 30.f);
		camPos = camTarget + glm::normalize(direction) * distance;
	}
	else if (key == GLFW_KEY_P && action == GLFW_PRESS)
	{
		// p: 원근 투영, Shift+P: 직각 투영
		perspective = (mods & GLFW_MOD_SHIFT) == 0;
		UpdateProjection();
	}
	else if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		ResetScene();
	}
	// 실습에 필요한 키 입력을 여기에 추가한다.
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		return;
	}
	glViewport(0, 0, width, height);
	aspect = static_cast<float>(width) / height;
	UpdateProjection();
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
	if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
	{
		return;
	}

	double x{}, y{};
	int width{}, height{};
	glfwGetCursorPos(window, &x, &y);
	glfwGetWindowSize(window, &width, &height);
	if (width <= 0 || height <= 0)
	{
		return;
	}
	// 화면상의 -1 ~ 1 좌표이다. 3D 공간 좌표와는 다르다.
	mousePos.x = static_cast<float>(2.0 * x / width - 1.0);
	mousePos.y = static_cast<float>(1.0 - 2.0 * y / height);
}

// ===== 셰이더 읽기와 연결 =====

GLuint CompileShader(GLenum shaderType, const string& path)
{
	string source;
	try
	{
		source = filetobuf(path);
	}
	catch (const exception& error)
	{
		cerr << error.what() << '\n';
		return 0;
	}
	const char* text = source.c_str();
	GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &text, nullptr);
	glCompileShader(shader);

	GLint success{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		GLchar log[512]{};
		glGetShaderInfoLog(shader, 512, nullptr, log);
		cerr << "Shader compilation failed: " << path << '\n' << log << '\n';
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

GLuint MakeShaderProgram()
{
	GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexShaderPath);
	GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath);
	if (vertex == 0 || fragment == 0)
	{
		glDeleteShader(vertex);
		glDeleteShader(fragment);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vertex);
	glAttachShader(program, fragment);
	glLinkProgram(program);
	glDeleteShader(vertex);
	glDeleteShader(fragment);

	GLint success{};
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		GLchar log[512]{};
		glGetProgramInfoLog(program, 512, nullptr, log);
		cerr << "Shader program link failed\n" << log << '\n';
		glDeleteProgram(program);
		return 0;
	}
	return program;
}
