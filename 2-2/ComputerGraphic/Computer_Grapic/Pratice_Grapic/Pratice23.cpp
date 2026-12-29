#include "general.h"
#include "read_file.h"
#include "readObj.h"

#include <exception>
#include <cmath>
#include <random>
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

struct Obstacle
{
	glm::vec3 position{ 0.f };
	glm::vec3 size{ 0.5f };
	glm::vec3 color{ 0.5f };
	void Draw(const glm::mat4& scene) const;
};

struct Robot
{
	glm::vec3 position{ 0.f };
	glm::vec3 direction{ 0.f, 0.f, -1.f };
	float speed = 1.f;
	float step = 0.f;
	float speedY = 0.f;
	bool jumping = false;
	bool jumpMove = false;

	void Update(float deltaTime);
	void Draw(const glm::mat4& scene) const;
};

Mesh cube;
Robot robot;
Obstacle obstacles[3];
bool doorOpen = false;
float doorHeight = 0.f;
GLuint planeVao{}, planeVbo{};

glm::vec3 camPos(6.f, 6.f, 10.f);
glm::vec3 camTarget(0.f, 1.f, 0.f);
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

void InitPlane();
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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 23", nullptr, nullptr);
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
	glEnable(GL_CULL_FACE);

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

	InitPlane();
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
	glDeleteBuffers(1, &planeVbo);
	glDeleteVertexArrays(1, &planeVao);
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
		projection = glm::ortho(-5.f * aspect, 5.f * aspect, -5.f, 5.f, 0.1f, 100.f);
	}
}

void CameraOrbit(float angle)
{
	glm::mat4 turn = glm::rotate(glm::mat4(1.f), glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	camPos = camTarget + glm::vec3(turn * glm::vec4(camPos - camTarget, 0.f));
}

// ===== 업데이트 =====

// 로봇 발의 높이가 장애물 윗면보다 낮으면 옆면에 막힌다.
bool HitObstacle(glm::vec3 pos, const Obstacle& obstacle)
{
	const float radius = 0.24f;
	return abs(pos.x - obstacle.position.x) < obstacle.size.x + radius &&
		abs(pos.z - obstacle.position.z) < obstacle.size.z + radius;
}

void Robot::Update(float deltaTime)
{
	step += speed * deltaTime * 6.f;
	glm::vec3 next = position;
	if (!jumping || jumpMove)
	{
		next += direction * speed * deltaTime;
	}
	bool blocked = abs(next.x) > 3.55f || abs(next.z) > 3.55f;
	for (const Obstacle& obstacle : obstacles)
	{
		float top = obstacle.position.y + obstacle.size.y;
		if (HitObstacle(next, obstacle) && position.y < top - 0.01f)
		{
			blocked = true;
		}
	}
	if (blocked)
	{
		direction = -direction;
	}
	else
	{
		position.x = next.x;
		position.z = next.z;
	}

	float previousY = position.y;
	speedY -= 7.f * deltaTime;
	position.y += speedY * deltaTime;
	float ground = 0.f;
	for (const Obstacle& obstacle : obstacles)
	{
		float top = obstacle.position.y + obstacle.size.y;
		if (HitObstacle(position, obstacle) && previousY >= top - 0.01f && speedY <= 0.f)
		{
			ground = glm::max(ground, top);
		}
	}
	if (position.y <= ground)
	{
		position.y = ground;
		speedY = 0.f;
		jumping = false;
		jumpMove = false;
	}
}

void StartAnime(float deltaTime)
{
	deltaTime = glm::min(deltaTime, 0.05f);
	float target = doorOpen ? 5.f : 0.f;
	float change = 2.f * deltaTime;
	if (doorHeight < target)
	{
		doorHeight = glm::min(doorHeight + change, target);
	}
	else
	{
		doorHeight = glm::max(doorHeight - change, target);
	}
	robot.Update(deltaTime);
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

void DrawCube(const glm::mat4& scene, glm::vec3 pos, glm::vec3 size, glm::vec3 color)
{
	glm::mat4 model = glm::translate(scene, pos);
	model = glm::scale(model, size);
	cube.Draw(model, color);
}

void Obstacle::Draw(const glm::mat4& scene) const
{
	DrawCube(scene, position, size, color);
}

void Robot::Draw(const glm::mat4& scene) const
{
	glm::mat4 model = glm::translate(scene, position);
	float angle = glm::degrees(atan2(-direction.x, -direction.z));
	model = glm::rotate(model, glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	DrawCube(model, glm::vec3(0.f, 0.9f, 0.f), glm::vec3(0.25f, 0.35f, 0.15f), glm::vec3(0.85f, 0.75f, 0.3f));
	DrawCube(model, glm::vec3(0.f, 1.45f, 0.f), glm::vec3(0.2f), glm::vec3(0.95f, 0.8f, 0.65f));
	DrawCube(model, glm::vec3(0.f, 1.45f, -0.23f), glm::vec3(0.05f, 0.05f, 0.08f), glm::vec3(0.8f, 0.3f, 0.2f));

	float swing = sin(step) * glm::clamp(speed * 30.f, 15.f, 55.f);
	for (int side = -1; side <= 1; side += 2)
	{
		glm::vec3 color = side < 0 ? glm::vec3(0.2f, 0.4f, 0.85f) : glm::vec3(0.85f, 0.25f, 0.2f);
		glm::mat4 arm = glm::translate(model, glm::vec3(side * 0.34f, 1.17f, 0.f));
		arm = glm::rotate(arm, glm::radians(swing * side), glm::vec3(1.f, 0.f, 0.f));
		DrawCube(arm, glm::vec3(0.f, -0.24f, 0.f), glm::vec3(0.08f, 0.24f, 0.08f), color);
		glm::mat4 leg = glm::translate(model, glm::vec3(side * 0.13f, 0.55f, 0.f));
		leg = glm::rotate(leg, glm::radians(-swing * side), glm::vec3(1.f, 0.f, 0.f));
		DrawCube(leg, glm::vec3(0.f, -0.275f, 0.f), glm::vec3(0.1f, 0.275f, 0.1f), color);
	}
}

void DrawWall(const glm::mat4& scene, glm::vec3 pos, glm::vec3 axis, float angle, glm::vec3 size, glm::vec3 color)
{
	glm::mat4 model = glm::translate(scene, pos);
	model = glm::rotate(model, glm::radians(angle), axis);
	model = glm::scale(model, size);
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(model));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(planeVao);
	glDrawArrays(GL_TRIANGLES, 0, 6);
}

void DrawFloor(const glm::mat4& scene)
{
	DrawWall(scene, glm::vec3(0.f), glm::vec3(1.f, 0.f, 0.f), -90.f, glm::vec3(4.f, 4.f, 1.f), glm::vec3(0.42f, 0.48f, 0.42f));
}

void DrawScene()
{
	glClearColor(0.8f, 0.85f, 0.95f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glm::mat4 scene = SceneTransform();
	DrawFloor(scene);
	DrawWall(scene, glm::vec3(0.f, 2.5f, -4.f), glm::vec3(0.f, 1.f, 0.f), 0.f, glm::vec3(4.f, 2.5f, 1.f), glm::vec3(0.55f, 0.65f, 0.8f));
	DrawWall(scene, glm::vec3(-4.f, 2.5f, 0.f), glm::vec3(0.f, 1.f, 0.f), 90.f, glm::vec3(4.f, 2.5f, 1.f), glm::vec3(0.8f, 0.6f, 0.5f));
	DrawWall(scene, glm::vec3(4.f, 2.5f, 0.f), glm::vec3(0.f, 1.f, 0.f), -90.f, glm::vec3(4.f, 2.5f, 1.f), glm::vec3(0.8f, 0.75f, 0.5f));
	DrawWall(scene, glm::vec3(0.f, 5.f, 0.f), glm::vec3(1.f, 0.f, 0.f), 90.f, glm::vec3(4.f, 4.f, 1.f), glm::vec3(0.65f, 0.6f, 0.75f));
	// 문은 육면체로 만들어 안팎에서 열리는 모습을 볼 수 있다.
	DrawCube(scene, glm::vec3(0.f, 2.5f + doorHeight, 4.f), glm::vec3(4.f, 2.5f, 0.04f), glm::vec3(0.6f, 0.7f, 0.7f));
	for (const Obstacle& obstacle : obstacles)
	{
		obstacle.Draw(scene);
	}
	robot.Draw(scene);
}

void InitPlane()
{
	const glm::vec3 plane[] = { {-1.f, -1.f, 0.f}, {1.f, -1.f, 0.f}, {1.f, 1.f, 0.f},
		{-1.f, -1.f, 0.f}, {1.f, 1.f, 0.f}, {-1.f, 1.f, 0.f} };
	glGenVertexArrays(1, &planeVao);
	glGenBuffers(1, &planeVbo);
	glBindVertexArray(planeVao);
	glBindBuffer(GL_ARRAY_BUFFER, planeVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(plane), plane, GL_STATIC_DRAW);
	glVertexAttribPointer(positionLocation, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(positionLocation);
	glBindVertexArray(0);
}

// ===== 초기화와 입력 =====

void ResetScene()
{
	robot = Robot{};
	doorOpen = false;
	doorHeight = 0.f;
	camPos = glm::vec3(6.f, 6.f, 10.f);
	camTarget = glm::vec3(0.f, 1.f, 0.f);
	camUp = glm::vec3(0.f, 1.f, 0.f);
	perspective = true;
	UpdateProjection();
	// 로봇 시작 위치 및 다른 장애물과 겹치지 않도록 배치한다.
	static mt19937 gen(random_device{}());
	uniform_real_distribution<float> coord(-2.8f, 2.8f);
	for (int i = 0; i < 3; ++i)
	{
		obstacles[i].size = glm::vec3(0.3f + 0.08f * i, 0.2f + 0.12f * i, 0.3f + 0.06f * i);
		obstacles[i].color = glm::vec3(0.35f + 0.2f * i, 0.55f, 0.35f);
		bool valid;
		do
		{
			obstacles[i].position = glm::vec3(coord(gen), obstacles[i].size.y, coord(gen));
			valid = glm::length(glm::vec2(obstacles[i].position.x, obstacles[i].position.z)) > 1.5f;
			for (int j = 0; j < i; ++j)
			{
				glm::vec3 delta = obstacles[i].position - obstacles[j].position;
				if (abs(delta.x) < obstacles[i].size.x + obstacles[j].size.x + 0.3f &&
					abs(delta.z) < obstacles[i].size.z + obstacles[j].size.z + 0.3f)
				{
					valid = false;
				}
			}
		} while (!valid);
	}
}

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT)
	{
		return;
	}
	float sign = (mods & GLFW_MOD_SHIFT) ? -1.f : 1.f;
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
	else if (key == GLFW_KEY_W)
	{
		robot.direction = glm::vec3(0.f, 0.f, -1.f);
		robot.jumpMove = robot.jumping;
	}
	else if (key == GLFW_KEY_S)
	{
		robot.direction = glm::vec3(0.f, 0.f, 1.f);
		robot.jumpMove = robot.jumping;
	}
	else if (key == GLFW_KEY_A)
	{
		robot.direction = glm::vec3(-1.f, 0.f, 0.f);
		robot.jumpMove = robot.jumping;
	}
	else if (key == GLFW_KEY_D)
	{
		robot.direction = glm::vec3(1.f, 0.f, 0.f);
		robot.jumpMove = robot.jumping;
	}
	else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
	{
		robot.speed = glm::min(robot.speed + 0.2f, 2.f);
	}
	else if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
	{
		robot.speed = glm::max(robot.speed - 0.2f, 0.2f);
	}
	else if (key == GLFW_KEY_J && action == GLFW_PRESS && !robot.jumping)
	{
		robot.speedY = 4.f;
		robot.jumping = true;
	}
	else if (key == GLFW_KEY_O && action == GLFW_PRESS)
	{
		doorOpen = !doorOpen;
	}
	else if (key == GLFW_KEY_I && action == GLFW_PRESS)
	{
		ResetScene();
	}
	else if (key == GLFW_KEY_Z || key == GLFW_KEY_X)
	{
		glm::vec3 offset = key == GLFW_KEY_X ? glm::vec3(0.2f * sign, 0.f, 0.f) : glm::vec3(0.f, 0.f, 0.2f * sign);
		camPos += offset;
		camTarget += offset;
	}
	else if (key == GLFW_KEY_Y)
	{
		CameraOrbit(3.f * sign);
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
