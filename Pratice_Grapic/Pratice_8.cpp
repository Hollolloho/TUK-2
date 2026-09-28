#include "general.h"
#include "read_file.h"

#include <vector>
#include <random>
#include <algorithm>
#include <cmath>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.f, 1.f);
uniform_real_distribution<float> wid(0.05f, 0.15f);
uniform_real_distribution<float> hgt(0.2f, 0.35f);

enum Mode
{
	FACE,
	LINE
};

struct Vertex
{
	float x, y;
	float r, g, b;
};

struct Triangle
{
	Vertex vertex;
	float width, height;
	float scale = 1.0f;
	bool growing = true;
	bool active;
	Mode mode = FACE;
};

vector<Triangle> triangles{};

GLuint shaderProgramID{};
GLuint vao{};
GLuint vbo{};
GLint selectedUniformLocation{ -1 };

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
int ColideQuadrant(double mx, double my);
void DrawScene();

GLuint makeShaderProgram();

Vertex InitVertex(float x, float y, float r, float g, float b)
{
	return { x, y, r, g, b };
}

float GetMaxScale(const Triangle& triangle)
{
	// 축과 창 가장자리 중 가까운 쪽까지의 거리가 최대 반폭/반높이이다.
	const float x = std::abs(triangle.vertex.x);
	const float y = std::abs(triangle.vertex.y);
	const float marginX = (std::min)(x, 1.0f - x);
	const float marginY = (std::min)(y, 1.0f - y);
	if (marginX <= 0.0f || marginY <= 0.0f ||
		triangle.width <= 0.0f || triangle.height <= 0.0f) return 0.0f;

	return (std::min)(1.5f,
		(std::min)(marginX / triangle.width, marginY / triangle.height));
}

void ConvertMouse(GLFWwindow* window, double& mx, double& my)
{
	mx = mx / windowWidth * 2.0 - 1.0;
	my = 1.0 - my / windowHeight * 2.0;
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
		windowWidth, windowHeight, "Practice 8", nullptr, nullptr);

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

	glViewport(0, 0, windowWidth, windowHeight);
	shaderProgramID = makeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	InitVertexBuffer();
	selectedUniformLocation = glGetUniformLocation(shaderProgramID, "uSelected");
	triangles.resize(4);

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

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_A)
	{
		for (auto& it : triangles)
		{
			it.mode = FACE;
		}
	}
	else if (key == GLFW_KEY_B)
	{
		for (auto& it : triangles)
		{
			it.mode = LINE;	
		}
	}
	else if (key == GLFW_KEY_C)
	{
		triangles.clear();
	}
	else if (key == GLFW_KEY_Q)
	{
		glfwSetWindowShouldClose(window, true);
	}
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertMouse(window, mx, my);

		int quadrant = ColideQuadrant(mx, my);
		
		Triangle triangle;
		triangle.active = true;
		triangle.vertex.x = mx;
		triangle.vertex.y = my;
		triangle.vertex.r = cor(gen);
		triangle.vertex.g = cor(gen);
		triangle.vertex.b = cor(gen);
		triangle.width = wid(gen);
		triangle.height = hgt(gen);
		const float maxScale = GetMaxScale(triangle);
		if (maxScale <= 0.0f) return;
		triangle.scale = (std::min)(1.0f, maxScale);
		triangle.growing = triangle.scale < maxScale;

		triangles[quadrant-1] = triangle;
	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{

		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertMouse(window, mx, my);

		int quadrant = ColideQuadrant(mx, my);

		if (quadrant > static_cast<int>(triangles.size())) return;
		Triangle& triangle = triangles[quadrant - 1];
		if (!triangle.active) return;

		// 우클릭마다 배율을 바꾸고, 상한/하한에 도달하면 방향을 바꾼다.
		const float maxScale = GetMaxScale(triangle);
		if (maxScale <= 0.0f) return;
		const float minScale = (std::min)(0.5f, maxScale * 0.5f);
		const float scaleStep = (maxScale - minScale) / 10.0f;
		triangle.scale += triangle.growing ? scaleStep : -scaleStep;

		if (triangle.scale >= maxScale)
		{
			triangle.scale = maxScale;
			triangle.growing = false;
		}
		else if (triangle.scale <= minScale)
		{
			triangle.scale = minScale;
			triangle.growing = true;
		}
	}
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	(void)window;
	glViewport(0, 0, width, height);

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
		GL_VERTEX_SHADER, "GLSL_Pratice/Pratice_8/Pratice_8.vert");
	const GLuint fragmentShader = compileShader(
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_8/Pratice_8.frag");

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

void InitVertexBuffer()
{
	// 링크된 셰이더 프로그램에서 각 입력 변수의 번호를 조회한다.
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");

	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	// 정점 3개를 담을 공간만 확보한다. 실제 데이터는 나중에 넣는다.
	glBufferData(GL_ARRAY_BUFFER, 3 * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);

	// 정점 하나: [x, y, r, g, b]. 위치는 맨 앞의 float 2개이다.
	// stride는 다음 정점의 같은 속성까지 이동할 거리
	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(positionAttribute);

	// 색은 x, y 뒤의 float 3개이며 다음 정점까지의 간격은 동일하다.
	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
		(void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(colorAttribute);

	// 현재 선택만 해제하며 VAO에 저장한 설정은 유지된다.
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void DrawScene()
{
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	const Vertex axes[] = {
		// 가로축
		InitVertex(-1.0f,  0.0f, 0.3f, 0.6f, 0.9f),
		InitVertex(1.0f,  0.0f, 0.3f, 0.6f, 0.9f),

		// 세로축
		InitVertex(0.0f, -1.0f, 0.3f, 0.6f, 0.9f),
		InitVertex(0.0f,  1.0f, 0.3f, 0.6f, 0.9f)
	};

	for (int i = 0; i < 4; i += 2)
	{
		glBufferSubData(GL_ARRAY_BUFFER, 0, 2 * sizeof(Vertex), &axes[i]);
		glDrawArrays(GL_LINES, 0, 2);
	}

	for (const auto& shape : triangles)
	{
		const Vertex& center = shape.vertex;
		const float width = shape.width * shape.scale;
		const float height = shape.height * shape.scale;

		// 위, 왼쪽 아래, 오른쪽 아래 꼭짓점에 같은 색을 지정한다.
		const Vertex vertices[] = {
			InitVertex(center.x, center.y + height,
				center.r, center.g, center.b),
			InitVertex(center.x - width, center.y - height,
				center.r, center.g, center.b),
			InitVertex(center.x + width, center.y - height,
				center.r, center.g, center.b)
		};

		// 이번 삼각형의 정점 3개로 VBO 내용을 교체한 뒤 그린다.
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
		const GLenum drawMode = shape.mode == LINE ? GL_LINE_LOOP : GL_TRIANGLES;
		glDrawArrays(drawMode, 0, 3);
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

int ColideQuadrant(double mx, double my)
{
	if (mx <= 0.0 && my >= 0.0) return 1;
	else if (mx > 0.0 && my >= 0.0) return 2;
	else if (mx <= 0.0 && my < 0.0) return 3;
	else return 4;
}
