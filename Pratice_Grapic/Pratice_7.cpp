#include "general.h"
#include "read_file.h"

#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const size_t MAX_SHAPES = 50;
const float MOVE_DISTANCE = 0.05f;

struct Vertex
{
	float x, y;
	float r, g, b;
};

struct Shape
{
	vector<Vertex> vertices;
	GLenum drawMode{};
	bool selected{};
	bool showDiagonal{};
};

vector<Shape> shapes;

GLuint shaderProgramID{};
GLuint vao{};
GLuint vbo{};
GLint selectedUniformLocation{-1};

mt19937 randomEngine{ random_device{}() };
uniform_real_distribution<float> positionRandom(-0.7f, 0.7f);
uniform_real_distribution<float> sizeRandom(0.08f, 0.18f);
uniform_real_distribution<float> colorRandom(0.15f, 0.95f);

GLuint compileShader(GLenum shaderType, const string& filePath);
GLuint makeShaderProgram();
void initializeVertexBuffer();
void drawScene();
void addShape(int key);
void moveShape(Shape& shape, float dx, float dy);
void moveSelectedShapes(float dx, float dy);
void moveAllShapes(float dx, float dy);
bool containsPoint(const Shape& shape, float x, float y);
void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);

Vertex makeVertex(float x, float y, float r, float g, float b)
{
	return { x, y, r, g, b };
}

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
		WINDOW_WIDTH, WINDOW_HEIGHT, "Practice 7", nullptr, nullptr);

	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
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

	glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
	shaderProgramID = makeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	selectedUniformLocation = glGetUniformLocation(shaderProgramID, "uSelected");
	initializeVertexBuffer();

	while (!glfwWindowShouldClose(window))
	{
		drawScene();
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

GLuint compileShader(GLenum shaderType, const string& filePath)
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
	const GLuint vertexShader = compileShader(
		GL_VERTEX_SHADER, "GLSL_Pratice/Pratice_7/Pratice_7.vert");
	const GLuint fragmentShader = compileShader(
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_7/Pratice_7.frag");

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

void initializeVertexBuffer()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, 6 * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);

	// location 0: position x, y
	glVertexAttribPointer(
		0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, x)));
	glEnableVertexAttribArray(0);

	// location 1: color r, g, b
	glVertexAttribPointer(
		1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, r)));
	glEnableVertexAttribArray(1);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void drawScene()
{
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glLineWidth(3.0f);

	for (const Shape& shape : shapes)
	{
		glBufferSubData(
			GL_ARRAY_BUFFER,
			0,
			shape.vertices.size() * sizeof(Vertex),
			shape.vertices.data());

		glUniform1i(selectedUniformLocation, shape.selected ? 1 : 0);
		glDrawArrays(shape.drawMode, 0, static_cast<GLsizei>(shape.vertices.size()));

		if (shape.showDiagonal)
		{
			// The two rectangle triangles share vertices 0 and 2.
			const Vertex diagonal[] = {
				makeVertex(shape.vertices[0].x, shape.vertices[0].y, 0.0f, 0.0f, 0.0f),
				makeVertex(shape.vertices[2].x, shape.vertices[2].y, 0.0f, 0.0f, 0.0f)
			};
			glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(diagonal), diagonal);
			glUniform1i(selectedUniformLocation, 0);
			glDrawArrays(GL_LINES, 0, 2);
		}
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void addShape(int key)
{
	if (shapes.size() >= MAX_SHAPES)
	{
		cout << "A maximum of 50 shapes can be drawn.\n";
		return;
	}

	const float centerX = positionRandom(randomEngine);
	const float centerY = positionRandom(randomEngine);
	const float halfSize = sizeRandom(randomEngine);
	const float r = colorRandom(randomEngine);
	const float g = colorRandom(randomEngine);
	const float b = colorRandom(randomEngine);

	Shape shape;
	auto vertex = [=](float x, float y)
	{
		return makeVertex(x, y, r, g, b);
	};

	if (key == GLFW_KEY_P)
	{
		constexpr float pointSize = 0.025f;
		shape.drawMode = GL_TRIANGLES;
		shape.vertices = {
			vertex(centerX - pointSize, centerY - pointSize),
			vertex(centerX + pointSize, centerY - pointSize),
			vertex(centerX + pointSize, centerY + pointSize),
			vertex(centerX - pointSize, centerY - pointSize),
			vertex(centerX + pointSize, centerY + pointSize),
			vertex(centerX - pointSize, centerY + pointSize)
		};
	}
	else if (key == GLFW_KEY_E)
	{
		shape.drawMode = GL_LINES;
		shape.vertices = {
			vertex(centerX - halfSize, centerY - halfSize),
			vertex(centerX + halfSize, centerY + halfSize)
		};
	}
	else if (key == GLFW_KEY_T)
	{
		shape.drawMode = GL_TRIANGLES;
		shape.vertices = {
			vertex(centerX, centerY + halfSize),
			vertex(centerX - halfSize, centerY - halfSize),
			vertex(centerX + halfSize, centerY - halfSize)
		};
	}
	else if (key == GLFW_KEY_R)
	{
		shape.drawMode = GL_TRIANGLES;
		shape.showDiagonal = true;
		shape.vertices = {
			vertex(centerX - halfSize, centerY - halfSize),
			vertex(centerX + halfSize, centerY - halfSize),
			vertex(centerX + halfSize, centerY + halfSize),
			vertex(centerX - halfSize, centerY - halfSize),
			vertex(centerX + halfSize, centerY + halfSize),
			vertex(centerX - halfSize, centerY + halfSize)
		};
	}

	shapes.push_back(move(shape));
}

void moveShape(Shape& shape, float dx, float dy)
{
	float minX = shape.vertices.front().x;
	float maxX = shape.vertices.front().x;
	float minY = shape.vertices.front().y;
	float maxY = shape.vertices.front().y;

	for (const Vertex& vertex : shape.vertices)
	{
		minX = min(minX, vertex.x);
		maxX = max(maxX, vertex.x);
		minY = min(minY, vertex.y);
		maxY = max(maxY, vertex.y);
	}

	dx = clamp(dx, -1.0f - minX, 1.0f - maxX);
	dy = clamp(dy, -1.0f - minY, 1.0f - maxY);

	for (Vertex& vertex : shape.vertices)
	{
		vertex.x += dx;
		vertex.y += dy;
	}
}

void moveSelectedShapes(float dx, float dy)
{
	for (Shape& shape : shapes)
	{
		if (shape.selected)
		{
			moveShape(shape, dx, dy);
		}
	}
}

void moveAllShapes(float dx, float dy)
{
	if (shapes.empty())
	{
		return;
	}

	float minX = shapes.front().vertices.front().x;
	float maxX = minX;
	float minY = shapes.front().vertices.front().y;
	float maxY = minY;

	for (const Shape& shape : shapes)
	{
		for (const Vertex& vertex : shape.vertices)
		{
			minX = min(minX, vertex.x);
			maxX = max(maxX, vertex.x);
			minY = min(minY, vertex.y);
			maxY = max(maxY, vertex.y);
		}
	}

	dx = clamp(dx, -1.0f - minX, 1.0f - maxX);
	dy = clamp(dy, -1.0f - minY, 1.0f - maxY);

	for (Shape& shape : shapes)
	{
		for (Vertex& vertex : shape.vertices)
		{
			vertex.x += dx;
			vertex.y += dy;
		}
	}
}

bool containsPoint(const Shape& shape, float x, float y)
{
	float minX = shape.vertices.front().x;
	float maxX = shape.vertices.front().x;
	float minY = shape.vertices.front().y;
	float maxY = shape.vertices.front().y;

	for (const Vertex& vertex : shape.vertices)
	{
		minX = min(minX, vertex.x);
		maxX = max(maxX, vertex.x);
		minY = min(minY, vertex.y);
		maxY = max(maxY, vertex.y);
	}

	const float padding = shape.drawMode == GL_LINES ? 0.03f : 0.0f;
	return minX - padding <= x && x <= maxX + padding &&
		minY - padding <= y && y <= maxY + padding;
}

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
	(void)scanCode;
	(void)mods;

	if (action != GLFW_PRESS && action != GLFW_REPEAT)
	{
		return;
	}

	if (key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, true);
		return;
	}

	if (action == GLFW_PRESS &&
		(key == GLFW_KEY_P || key == GLFW_KEY_E ||
		 key == GLFW_KEY_T || key == GLFW_KEY_R))
	{
		addShape(key);
		return;
	}

	if (action == GLFW_PRESS && key == GLFW_KEY_C)
	{
		shapes.clear();
		return;
	}

	switch (key)
	{
	case GLFW_KEY_W: moveSelectedShapes(0.0f, MOVE_DISTANCE); break;
	case GLFW_KEY_A: moveSelectedShapes(-MOVE_DISTANCE, 0.0f); break;
	case GLFW_KEY_S: moveSelectedShapes(0.0f, -MOVE_DISTANCE); break;
	case GLFW_KEY_D: moveSelectedShapes(MOVE_DISTANCE, 0.0f); break;

	case GLFW_KEY_I: moveSelectedShapes(-MOVE_DISTANCE, MOVE_DISTANCE); break;
	case GLFW_KEY_J: moveSelectedShapes(MOVE_DISTANCE, MOVE_DISTANCE); break;
	case GLFW_KEY_K: moveSelectedShapes(-MOVE_DISTANCE, -MOVE_DISTANCE); break;
	case GLFW_KEY_L: moveSelectedShapes(MOVE_DISTANCE, -MOVE_DISTANCE); break;

	case GLFW_KEY_1: moveAllShapes(-MOVE_DISTANCE, 0.0f); break;
	case GLFW_KEY_2: moveAllShapes(MOVE_DISTANCE, 0.0f); break;
	case GLFW_KEY_3: moveAllShapes(0.0f, MOVE_DISTANCE); break;
	case GLFW_KEY_4: moveAllShapes(0.0f, -MOVE_DISTANCE); break;
	}
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	(void)mods;

	if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
	{
		return;
	}

	double mouseX{};
	double mouseY{};
	int windowWidth{};
	int windowHeight{};
	glfwGetCursorPos(window, &mouseX, &mouseY);
	glfwGetWindowSize(window, &windowWidth, &windowHeight);

	const float x = static_cast<float>(mouseX / windowWidth * 2.0 - 1.0);
	const float y = static_cast<float>(1.0 - mouseY / windowHeight * 2.0);

	for (Shape& shape : shapes)
	{
		shape.selected = false;
	}

	for (auto it = shapes.rbegin(); it != shapes.rend(); ++it)
	{
		if (containsPoint(*it, x, y))
		{
			it->selected = true;
			break;
		}
	}
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	(void)window;
	glViewport(0, 0, width, height);
}
