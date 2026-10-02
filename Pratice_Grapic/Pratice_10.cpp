#define GLM_ENABLE_EXPERIMENTAL

#include "general.h"
#include "read_file.h"

#include <vector>
#include <random>
#include <glm/gtx/rotate_vector.hpp>
#include <cstddef>
#include <algorithm>
#include <cmath>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const float shapeWidth = 0.2f;
const float shapeHeight = 0.2f;
const float snapTolerance = 0.03f;
bool dragging = false;
int selectIdx = -1;
glm::vec2 dragOffset{};

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.f, 1.f);
uniform_real_distribution<float> pos(-1.f, 0.2f);

struct Vertex
{
	glm::vec2 position;
	glm::vec3 color;
};

enum class ShapeType
{
	Triangle,
	RightTriangle,
	Rectangle
};

struct Shape
{
	ShapeType type;
	Vertex vertex;
	int index = -1;
	float angle = 0.0f;
	bool locked = false;
};
struct CorrectShape
{
	ShapeType type;
	Vertex vertex;
	int index = -1;
	float angle = 0.0f;
};

GLuint shaderProgramID{};
GLuint vao{};
GLuint vbo{};
GLuint lineVao{};
GLuint lineVbo{};
GLuint correctVao{};
GLuint correctVbo{};
GLsizei sceneVertexCount{};
GLsizei correctVertexCount{};

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
void InitShape();
void InitCorrectShapes();
bool IsMatchingShape(const Shape& shape);
bool TrySnapShape(Shape& shape);
void AppendShapeVertices(const Shape& shape, vector<Vertex>& vertices);
void AppendCorrectShapeVertices(const CorrectShape& shape, vector<Vertex>& vertices);
void UpdateShapeBuffer();
void DrawScene();
void ConvertWindowPos(double& mx, double& my);
int containsPoint(float x, float y);
GLuint makeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& filePath);

vector<Shape> shapes;
vector<CorrectShape> correct;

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

	GLFWwindow* window = glfwCreateWindow(
		windowWidth, windowHeight, "Practice 10", nullptr, nullptr);

	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetKeyCallback(window, keyCallback);
	glfwSetMouseButtonCallback(window, MouseButtonCallback);
	glfwSetCursorPosCallback(window, CursorPosCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	glViewport(0, 0, windowWidth, windowHeight);
	shaderProgramID = makeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	InitShape();
	InitVertexBuffer();

	while (!glfwWindowShouldClose(window))
	{
		UpdateShapeBuffer();
		DrawScene();
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteBuffers(1, &lineVbo);
	glDeleteVertexArrays(1, &lineVao);
	glDeleteBuffers(1, &correctVbo);
	glDeleteVertexArrays(1, &correctVao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void ConvertWindowPos(double& mx, double& my)
{
	mx = static_cast<float>(mx / windowWidth * 2.0 - 1.0);
	my = static_cast<float>(1.0 - my / windowHeight * 2.0);
}

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_Q)
	{
		glfwSetWindowShouldClose(window, true);
	}
	else if (key == GLFW_KEY_R)
	{
		InitShape();
		UpdateShapeBuffer();
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
}

void InitVertexBuffer()
{
	// 링크된 셰이더 프로그램에서 각 입력 변수의 번호를 조회한다.
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");

	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glGenVertexArrays(1, &lineVao);
	glGenBuffers(1, &lineVbo);
	glGenVertexArrays(1, &correctVao);
	glGenBuffers(1, &correctVbo);

	glBindVertexArray(vao);
	UpdateShapeBuffer();
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	// 실제 구조체 크기와 멤버 위치를 사용해 정점 입력을 설정한다.
	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(positionAttribute);

	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, color)));
	glEnableVertexAttribArray(colorAttribute);

	// 정답 슬롯은 고정된 윤곽선이므로 별도 VAO/VBO로 관리한다.
	glBindVertexArray(correctVao);
	glBindBuffer(GL_ARRAY_BUFFER, correctVbo);

	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(positionAttribute);

	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, color)));
	glEnableVertexAttribArray(colorAttribute);

	// 선 전용 VAO도 자신의 VBO와 정점 입력 설정을 따로 기억한다.
	glBindVertexArray(lineVao);
	glBindBuffer(GL_ARRAY_BUFFER, lineVbo);

	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, position)));
	glEnableVertexAttribArray(positionAttribute);

	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, color)));
	glEnableVertexAttribArray(colorAttribute);

	// 현재 선택만 해제하며 VAO에 저장한 설정은 유지된다.
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}


GLuint CompileShader(GLenum shaderType, const string& filePath)
{
	const string shaderSource = filetobuf(filePath);
	const char* source = shaderSource.c_str();

	const GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint success{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

	if (!success)
	{
		GLchar errorLog[512]{};
		glGetShaderInfoLog(shader, 512, nullptr, errorLog);
		cerr << "Shader compilation failed: " << filePath << '\n'
			<< errorLog << '\n';
		glDeleteShader(shader);
		return 0;
	}

	return shader;
}

GLuint makeShaderProgram()
{
	const GLuint vertexShader = CompileShader(
		GL_VERTEX_SHADER, "GLSL_Pratice/Pratice_10/Pratice_10.vert");
	const GLuint fragmentShader = CompileShader(
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_10/Pratice_10.frag");

	if (vertexShader == 0 || fragmentShader == 0)
	{
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		return 0;
	}

	const GLuint shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	GLint success{};
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);

	if (!success)
	{
		GLchar errorLog[512]{};
		glGetProgramInfoLog(shaderProgram, 512, nullptr, errorLog);
		cerr << "Shader program link failed\n" << errorLog << '\n';
		glDeleteProgram(shaderProgram);
		return 0;
	}

	return shaderProgram;
}

void InitShape()
{
	dragging = false;
	selectIdx = -1;
	shapes.clear();
	correct.clear();
	correct.reserve(14);
	InitCorrectShapes();

	// 각 정답 슬롯과 같은 인덱스와 종류를 가진 왼쪽 조각을 만든다.
	shapes.reserve(correct.size());
	for (const auto& correctShape : correct)
	{
		Shape shape{};
		shape.type = correctShape.type;
		shape.index = correctShape.index;
		shape.angle = correctShape.angle;
		shape.vertex.position = { pos(gen), pos(gen) };
		shape.vertex.color = { cor(gen), cor(gen), cor(gen) };
		shapes.push_back(shape);
	}
}

void InitCorrectShapes()
{
	correct.clear();
	const glm::vec3 outlineColor{ 0.2f, 0.45f, 0.7f };

	auto addCorrectShape = [&](ShapeType type, float x, float y, float angle = 0.0f)
	{
		CorrectShape correctShape{};
		correctShape.type = type;
		correctShape.index = static_cast<int>(correct.size());
		correctShape.vertex.position = { x, y };
		correctShape.vertex.color = outlineColor;
		correctShape.angle = angle;
		correct.push_back(correctShape);
	};

	// 과제 예시 1: 사각형 네 개를 2x2로 배치한다.
	addCorrectShape(ShapeType::Rectangle, 0.50f, 0.78f);
	addCorrectShape(ShapeType::Rectangle, 0.70f, 0.78f);
	addCorrectShape(ShapeType::Rectangle, 0.50f, 0.58f);
	addCorrectShape(ShapeType::Rectangle, 0.70f, 0.58f);

	// 과제 예시 2: 삼각형 네 개의 꼭짓점이 중앙을 향하게 한다.
	addCorrectShape(ShapeType::Triangle, 0.60f, 0.32f, glm::radians(180.0f));
	addCorrectShape(ShapeType::Triangle, 0.60f, 0.12f);
	addCorrectShape(ShapeType::Triangle, 0.50f, 0.22f, glm::radians(-90.0f));
	addCorrectShape(ShapeType::Triangle, 0.70f, 0.22f, glm::radians(90.0f));

	// 과제 예시 3: 직각삼각형 두 개로 대각선이 있는 사각형을 만든다.
	addCorrectShape(ShapeType::RightTriangle, 0.60f, -0.13f);
	addCorrectShape(ShapeType::RightTriangle, 0.60f, -0.13f, glm::radians(180.0f));

	// 추가 모양판 1: 집(사각형 몸체 + 삼각형 지붕).
	addCorrectShape(ShapeType::Rectangle, 0.46f, -0.72f);
	addCorrectShape(ShapeType::Triangle, 0.46f, -0.52f);

	// 추가 모양판 2: 나무(사각형 줄기 + 삼각형 잎).
	addCorrectShape(ShapeType::Rectangle, 0.75f, -0.76f);
	addCorrectShape(ShapeType::Triangle, 0.75f, -0.61f);
}

bool IsMatchingShape(const Shape& shape)
{	
	for (const auto& cor : correct)
	{
		if (shape.index == cor.index && shape.vertex.position == cor.vertex.position) return true;
	}

	return false;
}

bool TrySnapShape(Shape& shape)
{
	for (const auto& target : correct)
	{
		if (shape.index != target.index) continue;

		const glm::vec2 difference = shape.vertex.position - target.vertex.position;

		if (std::abs(difference.x) <= snapTolerance
			&& std::abs(difference.y) <= snapTolerance)
		{
			shape.vertex.position = target.vertex.position;
			return IsMatchingShape(shape);
		}
	}
	return false;
}

void AppendShapeVertices(const Shape& shape, vector<Vertex>& vertices)
{
	// position은 도형의 왼쪽 아래 기준점, width/height는 전체 크기다.
	const float x = shape.vertex.position.x;
	const float y = shape.vertex.position.y;
	const float w = shapeWidth;
	const float h = shapeHeight;
	const glm::vec3& color = shape.vertex.color;
	const glm::vec2 center{ x + w * 0.5f, y + h * 0.5f };

	auto rotatePoint = [&](const glm::vec2& point)
	{
		return center + glm::rotate(point - center, shape.angle);
	};

	switch (shape.type)
	{
	case ShapeType::Triangle:
		vertices.push_back({ rotatePoint(glm::vec2{ x, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w * 0.5f, y + h }), color });
		break;
	case ShapeType::RightTriangle:
		vertices.push_back({ rotatePoint(glm::vec2{ x, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x, y + h }), color });
		break;
	case ShapeType::Rectangle:
		// 사각형도 삼각형 두 개로 구성하면 같은 그리기 명령을 쓸 수 있다.
		vertices.push_back({ rotatePoint(glm::vec2{ x, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w, y + h }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x, y }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x + w, y + h }), color });
		vertices.push_back({ rotatePoint(glm::vec2{ x, y + h }), color });
		break;
	}
}

void AppendCorrectShapeVertices(const CorrectShape& shape, vector<Vertex>& vertices)
{
	const float x = shape.vertex.position.x;
	const float y = shape.vertex.position.y;
	const float w = shapeWidth;
	const float h = shapeHeight;
	const glm::vec3& color = shape.vertex.color;
	const glm::vec2 center{ x + w * 0.5f, y + h * 0.5f };

	auto rotatePoint = [&](const glm::vec2& point)
	{
		return center + glm::rotate(point - center, shape.angle);
	};

	auto appendEdge = [&](glm::vec2 start, glm::vec2 end)
	{
		vertices.push_back({ rotatePoint(start), color });
		vertices.push_back({ rotatePoint(end), color });
	};

	switch (shape.type)
	{
	case ShapeType::Triangle:
		appendEdge({ x, y }, { x + w, y });
		appendEdge({ x + w, y }, { x + w * 0.5f, y + h });
		appendEdge({ x + w * 0.5f, y + h }, { x, y });
		break;
	case ShapeType::RightTriangle:
		appendEdge({ x, y }, { x + w, y });
		appendEdge({ x + w, y }, { x, y + h });
		appendEdge({ x, y + h }, { x, y });
		break;
	case ShapeType::Rectangle:
		appendEdge({ x, y }, { x + w, y });
		appendEdge({ x + w, y }, { x + w, y + h });
		appendEdge({ x + w, y + h }, { x, y + h });
		appendEdge({ x, y + h }, { x, y });
		break;
	}
}

void UpdateShapeBuffer()
{
	vector<Vertex> vertices;
	vertices.reserve(shapes.size() * 6);
	for (const auto& shape : shapes)
		AppendShapeVertices(shape, vertices);

	sceneVertexCount = static_cast<GLsizei>(vertices.size());
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	// 도형이 바뀔 때만 업로드한다. 매 프레임 다시 만들 필요가 없다.
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	const vector<Vertex> lines{
		{ { 0.4f, -1.0f }, { 0.2f, 0.45f, 0.7f } },
		{ { 0.4f,  1.0f }, { 0.2f, 0.45f, 0.7f } }
	};
	glBindBuffer(GL_ARRAY_BUFFER, lineVbo);
	glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(Vertex), lines.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	vector<Vertex> correctVertices;
	correctVertices.reserve(correct.size() * 8);
	for (const auto& correctShape : correct)
		AppendCorrectShapeVertices(correctShape, correctVertices);

	correctVertexCount = static_cast<GLsizei>(correctVertices.size());
	glBindBuffer(GL_ARRAY_BUFFER, correctVbo);
	glBufferData(GL_ARRAY_BUFFER, correctVertices.size() * sizeof(Vertex),
		correctVertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void DrawScene()
{

	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, sceneVertexCount);
	glBindVertexArray(lineVao);
	glDrawArrays(GL_LINES, 0, 2);
	glBindVertexArray(correctVao);
	glDrawArrays(GL_LINES, 0, correctVertexCount);
	glBindVertexArray(0);
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	double mx, my;
	glfwGetCursorPos(window, &mx, &my);
	ConvertWindowPos(mx, my);

	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		selectIdx = containsPoint(mx, my);
		dragging = selectIdx != -1;
		if (dragging)
		{
			const glm::vec2 mousePos{ static_cast<float>(mx), static_cast<float>(my) };
			dragOffset = mousePos - shapes[selectIdx].vertex.position;
		}
	}
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
	{
		dragging = false;

		if (selectIdx >= 0 && selectIdx < static_cast<int>(shapes.size())
			&& !shapes[selectIdx].locked && TrySnapShape(shapes[selectIdx]))
		{
			shapes[selectIdx].locked = true;
			UpdateShapeBuffer();
			cout << "lock" << endl;
		}

		selectIdx = -1;
	}
}

void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
	if (dragging && selectIdx >= 0 && selectIdx < static_cast<int>(shapes.size())
		&& !shapes[selectIdx].locked)
	{
		ConvertWindowPos(xpos, ypos);

		const glm::vec2 mousePos{ xpos, ypos };

		shapes[selectIdx].vertex.position = mousePos - dragOffset;
	}
}

int containsPoint(float x, float y)
{
	for (int i = 0; i < shapes.size(); ++i)
	{
		if (shapes[i].locked) continue;
		float minX = shapes[i].vertex.position.x - shapeWidth;
		float maxX = shapes[i].vertex.position.x + shapeWidth;
		float minY = shapes[i].vertex.position.y - shapeHeight;
		float maxY = shapes[i].vertex.position.y + shapeHeight;

		if (minX <= x && x <= maxX && minY <= y && y <= maxY)
		{
			return i;
		}
	}
	return -1;
}
