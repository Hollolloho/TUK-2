#include "general.h"
#include "read_file.h"

#include <vector>
#include <random>
#include <cstddef>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.f, 1.f);
uniform_real_distribution<float> pos(-1.f, 0.3f);
uniform_int_distribution<int> num(2, 5);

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
	float width;
	float height;
};

GLuint shaderProgramID{};
GLuint vao{};
GLuint vbo{};
GLsizei sceneVertexCount{};

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitShape();
void AddShapes(ShapeType type, int count);
void AppendShapeVertices(const Shape& shape, vector<Vertex>& vertices);
void UpdateShapeBuffer();
void DrawScene();
void ConvertWindowPos(double& mx, double& my);
GLuint makeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& filePath);

vector<Shape> shapes;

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
		DrawScene();
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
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
	if (action == GLFW_PRESS && key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, true);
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
	shapes.clear();
	shapes.reserve(15); // 종류별 최대 5개
	AddShapes(ShapeType::Triangle, num(gen));
	AddShapes(ShapeType::RightTriangle, num(gen));
	AddShapes(ShapeType::Rectangle, num(gen));
}

void AddShapes(ShapeType type, int count)
{
	for (int i = 0; i < count; ++i)
	{
		Shape shape{};
		shape.type = type;
		shape.vertex.position = { pos(gen), pos(gen) };
		shape.vertex.color = { cor(gen), cor(gen), cor(gen) };
		shape.width = 0.2f;
		shape.height = 0.2f;
		shapes.push_back(shape);
	}
}

void AppendShapeVertices(const Shape& shape, vector<Vertex>& vertices)
{
	// position은 도형의 왼쪽 아래 기준점, width/height는 전체 크기다.
	const float x = shape.vertex.position.x;
	const float y = shape.vertex.position.y;
	const float w = shape.width;
	const float h = shape.height;
	const glm::vec3& color = shape.vertex.color;

	switch (shape.type)
	{
	case ShapeType::Triangle:
		vertices.push_back({ { x, y }, color });
		vertices.push_back({ { x + w, y }, color });
		vertices.push_back({ { x + w * 0.5f, y + h }, color });
		break;
	case ShapeType::RightTriangle:
		vertices.push_back({ { x, y }, color });
		vertices.push_back({ { x + w, y }, color });
		vertices.push_back({ { x, y + h }, color });
		break;
	case ShapeType::Rectangle:
		// 사각형도 삼각형 두 개로 구성하면 같은 그리기 명령을 쓸 수 있다.
		vertices.push_back({ { x, y }, color });
		vertices.push_back({ { x + w, y }, color });
		vertices.push_back({ { x + w, y + h }, color });
		vertices.push_back({ { x, y }, color });
		vertices.push_back({ { x + w, y + h }, color });
		vertices.push_back({ { x, y + h }, color });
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
}


void DrawScene()
{
	const float line[]
	{
		0.4f, 1.0f,
		0.4f, -1.0f
	};

	InitVertexBuffer();
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, sceneVertexCount);
	glDrawArrays(GL_LINE, 0, 2);
	glBindVertexArray(0);
}
