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

struct Ball
{
	glm::vec3 position{ 0.f, 3.f, 0.f };
	glm::vec3 velocity{ 1.2f, 1.f, 0.9f };
	glm::vec3 color{ 0.1f, 0.2f, 1.f };
	float radius = 0.3f;

	void Update(float deltaTime);
	void Draw(const glm::mat4& scene) const;
};

struct Block
{
	glm::vec3 position{ 0.f };
	glm::vec3 size{ 0.5f };
	glm::vec3 color{ 0.5f };
	glm::vec2 velocity{ 0.f };

	void Update(float deltaTime);
	void Draw(const glm::mat4& scene) const;
};

Mesh cube;
vector<Ball> balls;
Block blocks[3];
GLuint sphereVao{}, sphereVbo{}, planeVao{}, planeVbo{};
GLsizei sphereCount{};
bool floorOpen = false;
bool dragging = false;
double mouseX = 0.0;
float sceneAngle = 0.f;
float roomAngle = 0.f;

glm::vec3 camPos(0.f, 2.5f, 17.f);
glm::vec3 camTarget(0.f, 2.5f, 0.f);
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

void InitShapes();
void cursorCallback(GLFWwindow* window, double x, double y);
void UpdateProjection();
glm::mat4 SceneTransform();
glm::vec3 RoomGravity();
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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 21", nullptr, nullptr);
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
	glfwSetCursorPosCallback(window, cursorCallback);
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

	InitShapes();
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
	glDeleteBuffers(1, &sphereVbo);
	glDeleteVertexArrays(1, &sphereVao);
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

glm::vec3 RoomGravity()
{
	// 중력은 화면 아래 방향이다. 회전한 공간의 좌표계로 바꾼다.
	glm::mat4 inverseTurn = glm::rotate(glm::mat4(1.f), glm::radians(-roomAngle), glm::vec3(0.f, 0.f, 1.f));
	return glm::vec3(inverseTurn * glm::vec4(0.f, -4.f, 0.f, 0.f));
}

void Ball::Update(float deltaTime)
{
	velocity += RoomGravity() * deltaTime;
	position += velocity * deltaTime;

	for (int axis = 0; axis < 3; ++axis)
	{
		float low = -3.f + radius;
		float high = 3.f - radius;
		if (axis == 1)
		{
			low = radius;
			high = 5.f - radius;
		}
		if (position[axis] > high)
		{
			position[axis] = high;
			velocity[axis] = -abs(velocity[axis]);
		}
		if (position[axis] < low && (axis != 1 || !floorOpen))
		{
			position[axis] = low;
			velocity[axis] = abs(velocity[axis]) * 0.88f;
		}
	}
}

void Block::Update(float deltaTime)
{
	glm::vec3 gravity = RoomGravity();
	velocity.x += gravity.x * deltaTime;
	velocity.y += gravity.y * deltaTime;
	// 바닥 위에서 미끄러지는 속도가 계속 커지지 않도록 마찰을 준다.
	velocity.x *= pow(0.3f, deltaTime);
	position.x += velocity.x * deltaTime;
	position.y += velocity.y * deltaTime;

	float left = -3.f + size.x;
	float right = 3.f - size.x;
	if (position.x < left)
	{
		position.x = left;
		velocity.x = 0.f;
	}
	else if (position.x > right)
	{
		position.x = right;
		velocity.x = 0.f;
	}
	if (!floorOpen && position.y < size.y)
	{
		position.y = size.y;
		velocity.y = 0.f;
	}
	else if (position.y > 5.f - size.y)
	{
		position.y = 5.f - size.y;
		velocity.y = 0.f;
	}
}

void StartAnime(float deltaTime)
{
	// 큰 프레임 시간도 작은 단계로 나눠 충돌이 벽을 통과하지 않게 한다.
	deltaTime = glm::min(deltaTime, 0.1f);
	int steps = 8;
	for (int i = 0; i < steps; ++i)
	{
		for (Ball& ball : balls)
		{
			ball.Update(deltaTime / steps);
		}
		for (Block& block : blocks)
		{
			block.Update(deltaTime / steps);
		}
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

void Ball::Draw(const glm::mat4& scene) const
{
	glm::mat4 model = glm::translate(scene, position);
	model = glm::scale(model, glm::vec3(radius));
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(model));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(sphereVao);
	glDrawArrays(GL_TRIANGLES, 0, sphereCount);
}

void Block::Draw(const glm::mat4& scene) const
{
	glm::mat4 model = glm::translate(scene, position);
	model = glm::scale(model, size);
	cube.Draw(model, color);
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
	if (!floorOpen)
	{
		DrawWall(scene, glm::vec3(0.f), glm::vec3(1.f, 0.f, 0.f), -90.f,
			glm::vec3(3.f, 3.f, 1.f), glm::vec3(0.42f));
	}
}

void DrawScene()
{
	glClearColor(0.f, 0.f, 0.f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glm::mat4 scene = glm::rotate(SceneTransform(), glm::radians(sceneAngle), glm::vec3(0.f, 1.f, 0.f));
	// 공간의 중심을 원점으로 옮겨 회전한 다음 다시 제자리로 옮긴다.
	scene = glm::translate(scene, glm::vec3(0.f, 2.5f, 0.f));
	scene = glm::rotate(scene, glm::radians(roomAngle), glm::vec3(0.f, 0.f, 1.f));
	scene = glm::translate(scene, glm::vec3(0.f, -2.5f, 0.f));
	DrawFloor(scene);
	DrawWall(scene, glm::vec3(0.f, 2.5f, -3.f), glm::vec3(0.f, 1.f, 0.f), 0.f, glm::vec3(3.f, 2.5f, 1.f), glm::vec3(0.72f));
	DrawWall(scene, glm::vec3(-3.f, 2.5f, 0.f), glm::vec3(0.f, 1.f, 0.f), 90.f, glm::vec3(3.f, 2.5f, 1.f), glm::vec3(0.36f));
	DrawWall(scene, glm::vec3(3.f, 2.5f, 0.f), glm::vec3(0.f, 1.f, 0.f), -90.f, glm::vec3(3.f, 2.5f, 1.f), glm::vec3(0.50f));
	DrawWall(scene, glm::vec3(0.f, 5.f, 0.f), glm::vec3(1.f, 0.f, 0.f), 90.f, glm::vec3(3.f, 3.f, 1.f), glm::vec3(0.30f));
	for (const Ball& ball : balls)
	{
		ball.Draw(scene);
	}
	for (const Block& block : blocks)
	{
		block.Draw(scene);
	}
}

// 공과 벽에 사용할 정점을 GPU에 올린다.
void InitShapes()
{
	vector<glm::vec3> vertices;
	const int lat = 16;
	const int lon = 24;
	for (int i = 0; i < lat; ++i)
	{
		float a = -glm::half_pi<float>() + glm::pi<float>() * i / lat;
		float b = -glm::half_pi<float>() + glm::pi<float>() * (i + 1) / lat;
		for (int j = 0; j < lon; ++j)
		{
			float c = glm::two_pi<float>() * j / lon;
			float d = glm::two_pi<float>() * (j + 1) / lon;
			glm::vec3 p1(cos(a) * cos(c), sin(a), cos(a) * sin(c));
			glm::vec3 p2(cos(b) * cos(c), sin(b), cos(b) * sin(c));
			glm::vec3 p3(cos(b) * cos(d), sin(b), cos(b) * sin(d));
			glm::vec3 p4(cos(a) * cos(d), sin(a), cos(a) * sin(d));
			vertices.insert(vertices.end(), { p1, p2, p3, p1, p3, p4 });
		}
	}
	sphereCount = static_cast<GLsizei>(vertices.size());
	glGenVertexArrays(1, &sphereVao);
	glGenBuffers(1, &sphereVbo);
	glBindVertexArray(sphereVao);
	glBindBuffer(GL_ARRAY_BUFFER, sphereVbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(positionLocation, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(positionLocation);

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
	balls.clear();
	balls.push_back(Ball{});
	floorOpen = false;
	sceneAngle = 0.f;
	roomAngle = 0.f;
	for (int i = 0; i < 3; ++i)
	{
		blocks[i] = Block{};
		blocks[i].size = glm::vec3(0.55f - i * 0.1f, 0.54f - i * 0.12f, 0.3f);
		blocks[i].position = glm::vec3(0.f, blocks[i].size.y, -1.8f + i * 1.8f);
		blocks[i].color = glm::vec3(0.7f + i * 0.1f, 0.08f, 0.08f);
	}
	camPos = glm::vec3(0.f, 2.5f, 17.f);
	camTarget = glm::vec3(0.f, 2.5f, 0.f);
	UpdateProjection();
}

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT)
	{
		return;
	}
	float direction = (mods & GLFW_MOD_SHIFT) ? -1.f : 1.f;
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
	else if (key == GLFW_KEY_B && action == GLFW_PRESS && balls.size() < 5)
	{
		Ball ball;
		ball.position.x = -1.5f + 0.6f * static_cast<float>(balls.size());
		ball.velocity.x = 0.7f + 0.2f * static_cast<float>(balls.size());
		ball.color = glm::vec3(0.1f, 0.2f, 1.f);
		balls.push_back(ball);
	}
	else if (key == GLFW_KEY_F && action == GLFW_PRESS)
	{
		floorOpen = !floorOpen;
	}
	else if (key == GLFW_KEY_Z)
	{
		camPos.z += 0.2f * direction;
		camTarget.z += 0.2f * direction;
	}
	else if (key == GLFW_KEY_Y)
	{
		sceneAngle += 3.f * direction;
	}
	else if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		ResetScene();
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
	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		dragging = action == GLFW_PRESS;
		double y{};
		glfwGetCursorPos(window, &mouseX, &y);
	}
}

void cursorCallback(GLFWwindow*, double x, double)
{
	if (dragging)
	{
		roomAngle += static_cast<float>(mouseX - x) * 0.4f;
	}
	mouseX = x;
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
