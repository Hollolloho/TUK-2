#include "general.h"
#include "read_file.h"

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

struct FaceRange
{
	GLint first;   // 이 면의 시작 정점
	GLsizei count; // 이 면의 정점 개수
};

// 직접 만든 정점을 GPU에 올리고 여러 객체에서 공유한다.
struct Mesh
{
	GLuint vao{};
	GLuint vbo{};
	GLsizei count{};
	vector<FaceRange> cubeRanges;

	void InitCube();
	void Draw(const glm::mat4& transform, const glm::vec3& color) const;
	void Clear();
};

// 실습의 객체에 맞게 변수와 함수를 추가하거나 구조체를 새로 만든다.
struct Object
{
	glm::vec3 position{ 0.f, 0.f, 0.f };
	glm::vec3 size{ 1.f, 1.f, 1.f };
	float size_cube = 0.2f;
	glm::vec3 color{ 0.9f, 0.45f, 0.15f };
	glm::vec3 playerColor{ 0.3f, 0.6f, 0.0f };
	float angle = 0.f;
	float swingAngle = 0.f;
	float maxAngle = 30.f;
	float minAngle = -30.f;

	glm::mat4 GetTransform(const glm::mat4& scene) const;
	void Update(float deltaTime);
	void Draw(const glm::mat4& scene, const Mesh& mesh) const;
	void GneDraw(const glm::mat4& scene, const Mesh& mesh)const;
	void PlayerDraw(const glm::mat4& scene, const Mesh& mesh) const;
	void CubeDraw(const glm::mat4& scene, const Mesh& mesh) const;
};



Mesh cube;
Object object;
bool pushP = false;
bool plusAngle = true;
bool minusAngle = false;
bool push_y = false;
bool push_Y = false;
float allAngle = -30.f;

glm::vec3 camPos(0.f, 1.f, 5.f);
glm::vec3 camTarget(0.f, 0.f, 0.f);
glm::vec3 camUp(0.f, 2.f, 0.f);
glm::mat4 projection(1.f);
glm::mat4 parentMatrix(1.f);

float aspect = 1.f;

GLuint shaderProgramID{};
GLint positionLocation = -1;
GLint transformLocation = -1;
GLint colorLocation = -1;

// ===== 함수 선언 =====

void UpdateProjection();
glm::mat4 SceneTransform();
glm::mat4 FloorTransform(const glm::mat4& scene);
void DrawFloor(const glm::mat4& scene);
void DrawScene();
void StartAnime(float deltaTime);
void RotationAll(float deltaTime);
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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Coding Test", nullptr, nullptr);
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

	cube.InitCube();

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

// ===== 정점 직접 만들기 =====

void Mesh::InitCube()
{
	// 각 면은 삼각형 두 개, 정점 6개로 만든다. 중심은 (0, 0, 0), 좌표 범위는 -0.5 ~ 0.5이다.
	const glm::vec3 vertices[] = {
		// 0: 위 (+Y)
		{ 0.5f, 0.5f, -0.5f }, { -0.5f, 0.5f, -0.5f }, { -0.5f, 0.5f, 0.5f },
		{ 0.5f, 0.5f, -0.5f }, { -0.5f, 0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f },
		// 1: 앞 (+Z)
		{ 0.5f, -0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f }, { -0.5f, 0.5f, 0.5f },
		{ 0.5f, -0.5f, 0.5f }, { -0.5f, 0.5f, 0.5f }, { -0.5f, -0.5f, 0.5f },
		// 2: 왼쪽 (-X)
		{ -0.5f, -0.5f, 0.5f }, { -0.5f, 0.5f, 0.5f }, { -0.5f, 0.5f, -0.5f },
		{ -0.5f, -0.5f, 0.5f }, { -0.5f, 0.5f, -0.5f }, { -0.5f, -0.5f, -0.5f },
		// 3: 아래 (-Y)
		{ -0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, 0.5f },
		{ -0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, 0.5f }, { -0.5f, -0.5f, 0.5f },
		// 4: 오른쪽 (+X)
		{ 0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, -0.5f }, { 0.5f, 0.5f, 0.5f },
		{ 0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, 0.5f }, { 0.5f, -0.5f, 0.5f },
		// 5: 뒤 (-Z)
		{ -0.5f, -0.5f, -0.5f }, { -0.5f, 0.5f, -0.5f }, { 0.5f, 0.5f, -0.5f },
		{ -0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f }
	};

	Clear();
	cubeRanges = { { 0, 6 }, { 6, 6 }, { 12, 6 }, { 18, 6 }, { 24, 6 }, { 30, 6 } };
	count = static_cast<GLsizei>(sizeof(vertices) / sizeof(vertices[0]));
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(static_cast<GLuint>(positionLocation), 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(static_cast<GLuint>(positionLocation));
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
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
	cubeRanges.clear();
}

// ===== 변환행렬 =====

glm::mat4 Object::GetTransform(const glm::mat4& scene) const
{
	glm::mat4 model = glm::translate(scene, position);
	model = glm::rotate(model, glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	model = glm::scale(model, size);
	return model;
}

glm::mat4 FloorTransform(const glm::mat4& scene)
{
	// 가로대 중심이 원점이므로 기둥 아래의 바닥 윗면은 y = -0.85이다.
	glm::mat4 model = glm::translate(scene, glm::vec3(0.f, -0.9f, 0.f));
	model = glm::scale(model, glm::vec3(1.f, 0.1f, 1.f));
	return model;
}

glm::mat4 SceneTransform()
{
	glm::mat4 view = glm::lookAt(camPos, camTarget, camUp);
	view = glm::rotate(view, glm::radians(allAngle), glm::vec3(0.f, 1.f, 0.f));
	return projection * view;
}

void UpdateProjection()
{
	projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 100.f);
}

// ===== 업데이트 =====

void Object::Update(float deltaTime)
{
	const float rad = 60.f;
	const float min_size = 0.1f;
	const float max_size = 0.3f;

	float t = glm::clamp(glm::abs(swingAngle / maxAngle), 0.f, 1.f);

	if (pushP)
	{
		if (plusAngle)
		{
			swingAngle += rad * deltaTime;

			if (swingAngle >= maxAngle)
			{
				swingAngle = maxAngle;
				plusAngle = false;
				minusAngle = true;
			}
		}
		else if (minusAngle)
		{
			swingAngle -= rad * deltaTime;

			if (swingAngle <= minAngle)
			{
				swingAngle = minAngle;
				minusAngle = false;
				plusAngle = true;
			}
		}
	}

	size_cube = min_size + ((max_size - min_size) * t);
}

void StartAnime(float deltaTime)
{
	object.Update(deltaTime);
	RotationAll(deltaTime);
	// 다른 객체의 Update도 여기에 호출한다.
}

void RotationAll(float deltaTime)
{
	if (push_y)
	{
		allAngle += 60.f * deltaTime;
	}
	else if (push_Y)
	{
		allAngle -= 60.f * deltaTime;
	}
	allAngle = std::fmod(allAngle, 360.f);
}

// ===== 그리기 =====

void Mesh::Draw(const glm::mat4& transform, const glm::vec3& color) const
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(vao);
	for (size_t i = 0; i < cubeRanges.size(); ++i)
	{
		glDrawArrays(GL_TRIANGLES, cubeRanges[i].first, cubeRanges[i].count);
	}
	glBindVertexArray(0);
}

void Object::Draw(const glm::mat4& scene, const Mesh& mesh) const
{
	glm::mat4 base = GetTransform(scene);

	// 가로대 중심을 (0, 0, 0)으로 두고 각 부품의 중심 위치를 정한다.
	// 왼쪽 기둥
	glm::mat4 model1 = glm::translate(base, glm::vec3(-0.4f, -0.45f, 0.f));
	model1 = glm::scale(model1, glm::vec3(0.1f, 0.8f, 0.1f));

	// 오른쪽 기둥
	glm::mat4 model2 = glm::translate(base, glm::vec3(0.4f, -0.45f, 0.f));
	model2 = glm::scale(model2, glm::vec3(0.1f, 0.8f, 0.1f));

	// 위쪽 가로대
	glm::mat4 model3 = glm::scale(base, glm::vec3(0.9f, 0.1f, 0.1f));

	mesh.Draw(model1, color);
	mesh.Draw(model2, color);
	mesh.Draw(model3, color);

	// 그네와 플레이어도 가로대 중심을 기준으로 회전한다.
	GneDraw(base, mesh);
	PlayerDraw(base, mesh);
	CubeDraw(scene, mesh);
}


void Object::GneDraw(const glm::mat4& parentMatrix, const Mesh& mesh) const
{
	// 부모 기준점에서 X축으로 회전
	glm::mat4 swing = glm::rotate(parentMatrix, glm::radians(swingAngle), glm::vec3(1.f, 0.f, 0.f));

	// 왼쪽 줄
	glm::mat4 model1 = glm::translate(swing, glm::vec3(-0.15f, -0.3f, 0.f));

	model1 = glm::scale(model1, glm::vec3(0.01f, 0.5f, 0.01f));

	// 오른쪽 줄
	glm::mat4 model2 = glm::translate(swing, glm::vec3(0.15f, -0.3f, 0.f));
	model2 = glm::scale(model2, glm::vec3(0.01f, 0.5f, 0.01f));

	// 아래쪽 좌판
	glm::mat4 model3 = glm::translate(swing, glm::vec3(0.f, -0.575f, 0.f));
	model3 = glm::scale(model3, glm::vec3(0.31f, 0.05f, 0.05f));

	mesh.Draw(model1, color);
	mesh.Draw(model2, color);
	mesh.Draw(model3, color);
}


void Object::PlayerDraw(const glm::mat4& scene, const Mesh& mesh) const
{
	glm::mat4 swing = glm::rotate(scene, glm::radians(swingAngle), glm::vec3(1.f, 0.f, 0.f));

	glm::mat4 model = glm::translate(swing, glm::vec3(0.f, -0.35f, 0.f));
	model = glm::scale(model, glm::vec3(0.1f, 0.4f, 0.1f));

	mesh.Draw(model, playerColor);
}

void Object::CubeDraw(const glm::mat4& scene, const Mesh& mesh) const
{
	glm::mat4 model = GetTransform(scene);
	// XZ 중심은 고정하고 크기가 바뀌어도 아랫면은 바닥에 맞춘다.
	model = glm::translate(model, glm::vec3(0.f, -0.85f + size_cube * 0.5f, 0.f));
	model = glm::scale(model, glm::vec3(size_cube));

	mesh.Draw(model, glm::vec3(1.f, 0.f, 1.f));
}

void DrawFloor(const glm::mat4& scene)
{
	const int tileCount = 4;
	const float tileSize = 0.8f; // 한 칸의 실제 가로·세로 길이
	const float floorSize = tileCount * tileSize; // 바닥 전체 길이
	// 바닥 왼쪽 끝에서 반 칸 들어온 곳이 첫 칸의 중심이다.
	const float start = -floorSize / 2.f + tileSize / 2.f;
	glm::vec3 color;

	for (int x = 0; x < tileCount; ++x)
	{
		for (int z = 0; z < tileCount; ++z)
		{
			float posX = start + x * tileSize;
			float posZ = start + z * tileSize;
			glm::mat4 model = FloorTransform(scene);
			model = glm::translate(model, glm::vec3(posX, 0.f, posZ));
			model = glm::scale(model, glm::vec3(tileSize, 1.f, tileSize));

			if ((x + z) % 2 == 0)
			{
				color = glm::vec3(0.3f, 0.3f, 0.3f);
			}
			else
			{
				color = glm::vec3(0.f, 0.f, 1.f);
			}
			cube.Draw(model, color);
		}
	}
}

void DrawScene()
{
	glClearColor(0.75f, 0.85f, 0.95f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);

	glm::mat4 scene = SceneTransform();
	DrawFloor(scene);
	object.Draw(scene, cube);
	// 다른 객체의 Draw도 여기에 호출한다.
}

// ===== 입력과 창 크기 변경 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
	if (action == GLFW_PRESS)
	{
		if (key == GLFW_KEY_Q && action == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, GLFW_TRUE);
		}
		else if (key == GLFW_KEY_P && action == GLFW_PRESS)
		{
			pushP = !pushP;
		}
		else if (key == GLFW_KEY_EQUAL && action == GLFW_PRESS)
		{
			object.maxAngle += 10.f;
			object.minAngle -= 10.f;
			if (object.maxAngle >= 180.f)
			{
				object.maxAngle = 180.f;
			}
			if (object.minAngle <= -180.f)
			{
				object.minAngle = -180.f;
			}
		}
		else if (key == GLFW_KEY_MINUS && action == GLFW_PRESS)
		{
			object.maxAngle -= 10.f;
			object.minAngle += 10.f;

			if (object.maxAngle <= 10.f)
			{
				object.maxAngle = 10.f;
			}
			if (object.minAngle >= -10.f)
			{
				object.minAngle = -10.f;
			}
		}
		else if (key == GLFW_KEY_Y)
		{
			if (mods & GLFW_MOD_SHIFT)
			{
				push_Y = !push_Y;
				push_y = false;
			}
			else
			{
				push_y = !push_y;
				push_Y = false;
			}
		}
		else if (key == GLFW_KEY_S)
		{
			pushP = false;
			push_y = false;
			push_Y = false;
		}
	}
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		// 왼쪽 버튼을 눌렀을 때 처리한다.
	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
	{
		// 오른쪽 버튼을 눌렀을 때 처리한다.
	}
	else if (action == GLFW_RELEASE)
	{
		// 버튼을 뗐을 때 처리한다.
	}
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
