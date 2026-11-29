#include "general.h"
#include "read_file.h"

#include <exception>
#include <filesystem>
#include <string>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 실습에 맞게 변경할 설정 =====

const int windowWidth = 1200;
const int windowHeight = 800;
const char* vertexShaderPath = "GLSL_Pratice/Base/Base.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Base/Base.frag";

const char* defaultVertexShader = R"(#version 330 core
in vec3 aPosition;
uniform mat4 uTransform;

void main()
{
	gl_Position = uTransform * vec4(aPosition, 1.0);
}
)";

const char* defaultFragmentShader = R"(#version 330 core
uniform vec3 uColor;
out vec4 FragColor;

void main()
{
	FragColor = vec4(uColor, 1.0);
}
)";

// 직접 만든 정점을 GPU에 올리고 여러 객체에서 공유한다.
struct Mesh
{
	GLuint vao{};
	GLuint vbo{};
	GLsizei count{};

	void InitCube();
	void Draw(const glm::mat4& transform, const glm::vec3& color);
	void Clear();
};

// 바닥 위에 놓을 큐브의 위치, 크기와 회전을 관리한다.
struct Object
{
	glm::vec3 position{ 0.f, 0.f, 0.f };
	glm::vec3 size{ 1.f, 1.f, 1.f };
	float size_cube = 1.f;
	float angle = 0.f;

	glm::mat4 GetTransform(const glm::mat4& scene);
	void Draw(const glm::mat4& scene, Mesh& mesh);
	void Body(const glm::mat4& scene, Mesh& mesh);
	void Arm(const glm::mat4& scene, Mesh& mesh);
	void Leg(const glm::mat4& scene, Mesh& mesh);
	void Head(const glm::mat4 & scene, Mesh& mesh);
	void LeftBox(const glm::mat4& scene, Mesh& mesh);
	void RightBox(const glm::mat4& scene, Mesh& mesh);

};

Mesh cube;
Object object;
float allAngle = 0.f; // 초기 시점은 정면으로 맞춘다.

float leftArmAngle = 0.f;
float rightArmAngle = 0.f;
float rightElbowAngle = 0.f; // 오른쪽 아래팔을 그릴 때 팔꿈치 회전에 사용한다.
float leftLegAngle = 0.f;
float rightLegAngle = 0.f;
float headAngle = 0.f;
float boxAngle = 0.f;

// 원점에서 거리 5, 정면의 위쪽 30도에 카메라를 둔다.
glm::vec3 camPos(0.f, 5.f * glm::sin(glm::radians(30.f)), 5.f * glm::cos(glm::radians(30.f)));
glm::vec3 camTarget(0.f, 0.f, 0.f);
glm::vec3 camUp(0.f, 2.f, 0.f);
int cameraOrbitDirection = 0; // 0은 정지, 1은 y 방향, -1은 Shift+Y 방향이다.
glm::mat4 projection(1.f);

float aspect = 1.f;

GLuint shaderProgramID{};
GLint positionLocation = -1;
GLint transformLocation = -1;
GLint colorLocation = -1;

// ===== 함수 선언 =====

void UpdateProjection();
glm::mat4 SceneTransform();
void CameraOrbit(float angle);
void CameraZoom(float distanceChange);
glm::mat4 FloorTransform(const glm::mat4& scene);
void DrawFloor(const glm::mat4& scene);
void DrawScene();
void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
GLuint MakeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& path, const char* defaultSource);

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
		double currentTime = glfwGetTime();
		float deltaTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		glfwPollEvents();
		if (cameraOrbitDirection != 0)
		{
			CameraOrbit(60.f * cameraOrbitDirection * deltaTime); // 방향에 따라 초당 60도로 공전한다.
		}
		DrawScene();
		glfwSwapBuffers(window);
	}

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
}

// ===== 변환행렬 =====

glm::mat4 Object::GetTransform(const glm::mat4& scene)
{
	glm::mat4 model = glm::translate(scene, position);
	model = glm::rotate(model, glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	model = glm::scale(model, size);
	return model;
}

glm::mat4 FloorTransform(const glm::mat4& scene)
{
	// 바닥의 중심은 y = 0이고, 두께가 0.1이므로 윗면은 y = 0.05이다.
	glm::mat4 model = glm::translate(scene, glm::vec3(0.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(1.f, 0.1f, 1.f));
	return model;
}

glm::mat4 SceneTransform()
{
	glm::mat4 view = glm::lookAt(camPos, camTarget, camUp);
	view = glm::rotate(view, glm::radians(allAngle), glm::vec3(0.f, 1.f, 0.f));
	return projection * view;
}

void CameraOrbit(float angle)
{
	// 시선 중심을 지나는 Y축을 기준으로 카메라 위치를 회전시킨다.
	glm::mat4 turn = glm::rotate(glm::mat4(1.f), glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	camPos = camTarget + glm::vec3(turn * glm::vec4(camPos - camTarget, 0.f));
}

void CameraZoom(float distanceChange)
{
	// 카메라가 바라보는 방향을 유지하며 시선 중심과의 거리를 조절한다.
	glm::vec3 offset = camPos - camTarget;
	float distance = glm::length(offset);
	if (distance == 0.f)
	{
		return;
	}

	float newDistance = glm::clamp(distance + distanceChange, 1.f, 20.f);
	camPos = camTarget + offset * (newDistance / distance);
}

void UpdateProjection()
{
	projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 100.f);
}

// ===== 그리기 =====

void Mesh::Draw(const glm::mat4& transform, const glm::vec3& color)
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, count);
	glBindVertexArray(0);
}

void Object::Draw(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 model = GetTransform(scene);
	Body(model, mesh);
}

void Object::Body(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 base = scene;
	glm::mat4 model = glm::translate(base, glm::vec3(0.f, 0.5f, 0.f));

	Arm(model, mesh);
	Leg(model, mesh);
	Head(model, mesh);

	model = glm::scale(model, glm::vec3(0.5f, 0.5f, 0.1f));
	mesh.Draw(model, glm::vec3(0.f, 1.f, 0.f));
}
void Object::Arm(const glm::mat4& scene, Mesh& mesh)
{
	constexpr float armLength = 0.3f;
	constexpr float halfArmLength = armLength * 0.5f;

	// 팔 윗끝을 기준으로 회전한 뒤 팔 중심으로 내려간다.
	glm::mat4 leftModel = glm::translate(scene, glm::vec3(-0.3f, halfArmLength, 0.f));
	glm::mat4 rightModel = glm::translate(scene, glm::vec3(0.3f, halfArmLength, 0.f));

	leftModel = glm::rotate(leftModel, glm::radians(leftArmAngle), glm::vec3(1.f, 0.f, 0.f));
	rightModel = glm::rotate(rightModel, glm::radians(rightArmAngle), glm::vec3(1.f, 0.f, 0.f));

	const glm::vec3 shoulderToCenter(0.f, -halfArmLength, 0.f);
	leftModel = glm::translate(leftModel, shoulderToCenter);
	rightModel = glm::translate(rightModel, shoulderToCenter);

	LeftBox(leftModel, mesh);
	RightBox(rightModel, mesh);

	leftModel = glm::scale(leftModel, glm::vec3(0.1f, armLength, 0.1f));
	rightModel = glm::scale(rightModel, glm::vec3(0.1f, armLength, 0.1f));

	mesh.Draw(leftModel, glm::vec3(1.f, 1.f, 0.f));
	mesh.Draw(rightModel, glm::vec3(1.f, 1.f, 0.f));

}
void Object::Leg(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 base = glm::translate(scene, glm::vec3(0.f, -0.35f, 0.f));;

	glm::mat4 leftModel = glm::translate(base, glm::vec3(-0.2f, 0.f, 0.f));
	glm::mat4 rightModel = glm::translate(base, glm::vec3(0.2f, 0.f, 0.f));

	leftModel = glm::rotate(leftModel, glm::radians(leftLegAngle), glm::vec3(1.f, 0.f, 0.f));
	rightModel = glm::rotate(rightModel, glm::radians(rightLegAngle), glm::vec3(1.f, 0.f, 0.f));

	leftModel = glm::scale(leftModel, glm::vec3(0.1f, 0.2f, 0.1f));
	rightModel = glm::scale(rightModel, glm::vec3(0.1f, 0.2f, 0.1f));

	mesh.Draw(leftModel, glm::vec3(0.5f, 0.5f, 1.f));
	mesh.Draw(rightModel, glm::vec3(0.5f, 0.5f, 1.f));


}
void Object::Head(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 base = glm::translate(scene, glm::vec3(0.f, 0.35f, 0.f));
	glm::mat4 model = glm::rotate(base, glm::radians(headAngle), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.3f, 0.3f, 0.1f));

	mesh.Draw(model, glm::vec3(1.f, 1.f, 1.f));
}

void Object::LeftBox(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 base = glm::translate(scene, glm::vec3(0.f, -0.2f, 0.f));
	glm::mat4 model = base;
	model = glm::rotate(model, glm::radians(boxAngle), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.15f, 0.15f, 0.15f));

	mesh.Draw(model, glm::vec3(0.f, 0.f, 0.f));
}

void Object::RightBox(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 base = glm::translate(scene, glm::vec3(0.f, -0.2f, 0.f));
	glm::mat4 model = base;
	model = glm::rotate(model, glm::radians(boxAngle), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.15f, 0.15f, 0.15f));

	mesh.Draw(model, glm::vec3(0.f, 0.f, 0.f));
}

void DrawFloor(const glm::mat4& scene)
{
	const float floorSize = 3.2f; // 바닥 전체의 가로·세로 길이
	glm::mat4 model = FloorTransform(scene);
	model = glm::scale(model, glm::vec3(floorSize, 1.f, floorSize));

	cube.Draw(model, glm::vec3(0.3f, 0.3f, 0.3f));
}


void DrawScene()
{
	glClearColor(0.75f, 0.85f, 0.95f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);

	glm::mat4 scene = SceneTransform();

	DrawFloor(scene);
	object.Draw(scene, cube);
}

// ===== 입력과 창 크기 변경 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
	if (key == GLFW_KEY_Q && action == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
	else if (key == GLFW_KEY_Y && action == GLFW_PRESS)
	{
		int direction = (mods & GLFW_MOD_SHIFT) ? -1 : 1;
		// 같은 방향의 키를 다시 누르면 정지하고, 다른 방향이면 즉시 전환한다.
		cameraOrbitDirection = (cameraOrbitDirection == direction) ? 0 : direction;
	}
	else if ((key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) &&
		(action == GLFW_PRESS || action == GLFW_REPEAT))
	{
		CameraZoom(-0.5f); // + 또는 = 키로 확대한다.
	}
	else if ((key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) &&
		(action == GLFW_PRESS || action == GLFW_REPEAT))
	{
		CameraZoom(0.5f); // - 키로 축소한다.
	}
	else if (action == GLFW_PRESS)
	{
		switch (key)
		{
		case GLFW_KEY_A:
			object.angle -= 15.f;
			break;
		case GLFW_KEY_D:
			object.angle += 15.f;
			break;
		case GLFW_KEY_1:
			rightArmAngle = (rightArmAngle == 0.f) ? -45.f : 0.f;
			break;
		case GLFW_KEY_2:
			rightElbowAngle = (rightElbowAngle == 0.f) ? -90.f : 0.f;
			break;
		}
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

GLuint CompileShader(GLenum shaderType, const string& path, const char* defaultSource)
{
	string source;
	try
	{
		source = filesystem::exists(path) ? filetobuf(path) : defaultSource;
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
	GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexShaderPath, defaultVertexShader);
	GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath, defaultFragmentShader);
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

// ===== CodingTest.cpp 끝 =====


// ===== 체크 무늬 타일 =====
/*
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
*/


// ===== 로봇 그리기 (계층 구조) =====
/*
// 전체 변환 -> 몸통 -> 목과 머리 -> 코
//                    -> 어깨 -> 팔
//                    -> 골반 -> 다리

// 1. Object 구조체의 Draw 선언 아래에 다음 네 줄을 추가한다.
	void BodyDraw(const glm::mat4& parent, Mesh& mesh);
	void HeadDraw(const glm::mat4& parent, Mesh& mesh);
	void ArmDraw(const glm::mat4& parent, Mesh& mesh, int side);
	void LegDraw(const glm::mat4& parent, Mesh& mesh, int side);

// 2. 기존 Object::Draw 정의를 아래의 다섯 함수 정의로 교체한다.
void Object::Draw(const glm::mat4& scene, Mesh& mesh)
{
	glm::mat4 root = GetTransform(scene);
	root = glm::translate(root, glm::vec3(0.f, 0.05f, 0.f));
	BodyDraw(root, mesh);
}

void Object::BodyDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 몸통 중심을 자식 부위의 기준점으로 사용한다.
	glm::mat4 body = glm::translate(parent, glm::vec3(0.f, 0.9f, 0.f));
	glm::mat4 model = glm::scale(body, glm::vec3(0.5f, 0.7f, 0.3f));
	mesh.Draw(model, glm::vec3(0.85f, 0.75f, 0.3f));

	// 위치를 정한 부모 행렬을 전달하고, 각 부위의 크기는 그리기 직전에 적용한다.
	HeadDraw(body, mesh);

	for (int side = -1; side <= 1; side += 2)
	{
		ArmDraw(body, mesh, side);
		LegDraw(body, mesh, side);
	}
}

void Object::HeadDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 몸통 윗면의 목 기준점에서 머리 중심으로 이동한다.
	glm::mat4 neck = glm::translate(parent, glm::vec3(0.f, 0.35f, 0.f));
	glm::mat4 head = glm::translate(neck, glm::vec3(0.f, 0.2f, 0.f));
	glm::mat4 model = glm::scale(head, glm::vec3(0.4f));
	mesh.Draw(model, glm::vec3(0.95f, 0.8f, 0.65f));

	// 코는 머리의 자식이므로 머리 기준 행렬에서 이동한다.
	model = glm::translate(head, glm::vec3(0.f, 0.f, -0.23f));
	model = glm::scale(model, glm::vec3(0.1f, 0.1f, 0.16f));
	mesh.Draw(model, glm::vec3(0.8f, 0.3f, 0.2f));
}

void Object::ArmDraw(const glm::mat4& parent, Mesh& mesh, int side)
{
	// side가 -1이면 왼팔, 1이면 오른팔이다.
	// 몸통에서 어깨 기준점으로 이동한 뒤 팔 중심까지 내려간다.
	glm::mat4 shoulder = glm::translate(parent, glm::vec3(side * 0.34f, 0.27f, 0.f));
	glm::mat4 model = glm::translate(shoulder, glm::vec3(0.f, -0.24f, 0.f));
	model = glm::scale(model, glm::vec3(0.16f, 0.48f, 0.16f));
	glm::vec3 color = side < 0 ? glm::vec3(0.2f, 0.4f, 0.85f) : glm::vec3(0.85f, 0.25f, 0.2f);
	mesh.Draw(model, color);
}

void Object::LegDraw(const glm::mat4& parent, Mesh& mesh, int side)
{
	// side가 -1이면 왼다리, 1이면 오른다리이다.
	// 몸통에서 골반 기준점으로 이동한 뒤 다리 중심까지 내려간다.
	glm::mat4 hip = glm::translate(parent, glm::vec3(side * 0.13f, -0.35f, 0.f));
	glm::mat4 model = glm::translate(hip, glm::vec3(0.f, -0.275f, 0.f));
	model = glm::scale(model, glm::vec3(0.2f, 0.55f, 0.2f));
	glm::vec3 color = side < 0 ? glm::vec3(0.2f, 0.4f, 0.85f) : glm::vec3(0.85f, 0.25f, 0.2f);
	mesh.Draw(model, color);
}
*/



// ===== 탱크 그리기 (계층 구조) =====
/*
// 실습19를 참고해 중앙 몸체와 포신·깃대가 하나씩인 탱크로 정리했다.
// 타일판 중앙은 x = 0, z = 0이며 바닥 윗면은 y = 0.05이다.
// 전체 변환 -> 하부 몸체 -> 중간 몸체 -> 상부 몸체 -> 포신
//                                               -> 깃대

// 1. Object 구조체의 Draw 선언 아래에 다음 다섯 줄을 추가한다.

	void TankLowerDraw(const glm::mat4& parent, Mesh& mesh);
	void TankMiddleDraw(const glm::mat4& parent, Mesh& mesh);
	void TankHighDraw(const glm::mat4& parent, Mesh& mesh);
	void TankGunDraw(const glm::mat4& parent, Mesh& mesh);
	void TankPoleDraw(const glm::mat4& parent, Mesh& mesh);

// 2. 기존 Object::Draw 정의를 아래의 여섯 함수 정의로 교체한다.

void Object::Draw(const glm::mat4& scene, Mesh& mesh)
{
	// 현재 Object.position이 (0, 0, 0)이므로 몸체 중심은 타일판 중앙이다.
	glm::mat4 root = GetTransform(scene);
	root = glm::translate(root, glm::vec3(0.f, 0.05f, 0.f));
	TankLowerDraw(root, mesh);
}

void Object::TankLowerDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 중앙의 하부 몸체 하나를 바닥 위에 놓는다.
	glm::mat4 model = glm::translate(parent, glm::vec3(0.f, 0.2f, 0.f));
	model = glm::scale(model, glm::vec3(1.9f, 0.4f, 0.8f));
	mesh.Draw(model, glm::vec3(0.9412f, 0.9020f, 0.5490f));

	TankMiddleDraw(parent, mesh);
}

void Object::TankMiddleDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 하부 몸체 위에 중간 몸체 하나를 배치한다.
	glm::mat4 middle = glm::translate(parent, glm::vec3(0.f, 0.48f, 0.f));
	glm::mat4 model = glm::scale(middle, glm::vec3(1.9f, 0.16f, 0.6f));
	mesh.Draw(model, glm::vec3(0.7412f, 0.7176f, 0.4196f));

	TankHighDraw(middle, mesh);
}

void Object::TankHighDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 중앙의 상부 몸체 하나를 포신과 깃대의 부모로 사용한다.
	glm::mat4 upper = glm::translate(parent, glm::vec3(0.f, 0.28f, 0.f));
	glm::mat4 model = glm::scale(upper, glm::vec3(0.8f, 0.4f, 0.8f));
	mesh.Draw(model, glm::vec3(0.4196f, 0.5569f, 0.1373f));

	TankGunDraw(upper, mesh);
	TankPoleDraw(upper, mesh);
}

void Object::TankGunDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 상부 몸체 앞면에 포신 하나를 붙인다.
	glm::mat4 gun = glm::translate(parent, glm::vec3(0.f, 0.f, 0.4f));
	glm::mat4 model = glm::translate(gun, glm::vec3(0.f, 0.f, 0.5f));
	model = glm::rotate(model, glm::radians(90.f), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.05f, 1.f, 0.05f));
	mesh.Draw(model, glm::vec3(0.22f, 0.24f, 0.20f));
}

void Object::TankPoleDraw(const glm::mat4& parent, Mesh& mesh)
{
	// 상부 몸체 윗면에 깃대 하나를 붙인다.
	glm::mat4 pole = glm::translate(parent, glm::vec3(0.f, 0.2f, 0.f));
	glm::mat4 model = glm::translate(pole, glm::vec3(0.f, 0.5f, 0.f));
	model = glm::scale(model, glm::vec3(0.05f, 1.f, 0.05f));
	mesh.Draw(model, glm::vec3(0.55f, 0.35f, 0.16f));
}
*/
