#include "general.h"
#include "read_file.h"

#include <vector>
#include <random>
#include <cmath>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const float windowRatio = static_cast<float>(windowWidth) / windowHeight;
const int maxTail = 2000;
const float pi = 3.141592f;
const float timeStep = 1.0f / 120.0f;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.0f, 1.0f);
uniform_real_distribution<float> wid(0.05f, 0.1f);
uniform_real_distribution<float> hgt(0.1f, 0.18f);
uniform_real_distribution<float> spd(0.25f, 0.55f);
uniform_real_distribution<float> dir(0.0f, 2.0f * pi);

enum Mode
{
	STOP,
	BOUNCE,
	HORIZONTAL,
	VERTICAL,
	SPIRAL
};

struct Vertex
{
	float x, y;
	float r, g, b;
};

struct Triangle
{
	Vertex vertex{};
	float width{}, height{};
	bool active = false;
	int quadrant{};
	float speed{};
	float dx{}, dy{};
	float angle = 0.0f;
	bool turning = false;
	float targetY{};
	float spiralX{}, spiralY{};
	float radius{}, maxRadius{};
	float spiralAngle{};
	float turn = 1.0f;
	float radiusDirection = 1.0f;
	Vertex tail[maxTail]{};
	int tailCount = 0;
};

vector<Triangle> triangles(4);
Mode mode = STOP;

GLuint shaderProgramID{};
GLuint vao{};
GLuint vbo{};

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
int ColideQuadrant(double mx, double my);
void GetBounds(const Triangle& triangle, float& left, float& right,
	float& bottom, float& top);
void InitMovement(Triangle& triangle);
void AddTail(Triangle& triangle);
void StartAnime(float deltaTime);
void DrawScene();
GLuint makeShaderProgram();

Vertex InitVertex(float x, float y, float r, float g, float b)
{
	return { x, y, r, g, b };
}

void ConvertMouse(GLFWwindow* window, double& mx, double& my)
{
	int width, height;
	glfwGetWindowSize(window, &width, &height);
	if (width <= 0 || height <= 0) return;
	mx = mx / width * 2.0 - 1.0;
	my = 1.0 - my / height * 2.0;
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
		windowWidth, windowHeight, "Practice 9", nullptr, nullptr);
	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	// 화면에서도 삼각형의 비율과 원형 경로가 유지되도록 창 비율을 맞춘다.
	glfwSetWindowAspectRatio(window, windowWidth, windowHeight);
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

	cout << "Left click: create a triangle in each quadrant\n"
		<< "1: bounce, 2: horizontal zigzag, 3: vertical zigzag\n"
		<< "4: spiral with a red tail, C: clear, Q: quit\n";

	double previousTime = glfwGetTime();
	double remainingTime = 0.0;
	while (!glfwWindowShouldClose(window))
	{
		const double currentTime = glfwGetTime();
		double deltaTime = currentTime - previousTime;
		previousTime = currentTime;
		// 창을 오래 끌거나 멈췄을 때 한꺼번에 너무 멀리 이동하지 않는다.
		if (deltaTime > 0.1) deltaTime = 0.1;
		remainingTime += deltaTime;
		while (remainingTime >= timeStep)
		{
			StartAnime(timeStep);
			remainingTime -= timeStep;
		}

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

	if (key >= GLFW_KEY_1 && key <= GLFW_KEY_4)
	{
		if (key == GLFW_KEY_1) mode = BOUNCE;
		else if (key == GLFW_KEY_2) mode = HORIZONTAL;
		else if (key == GLFW_KEY_3) mode = VERTICAL;
		else if (key == GLFW_KEY_4) mode = SPIRAL;

		for (auto& triangle : triangles)
		{
			if (triangle.active) InitMovement(triangle);
		}
	}
	else if (key == GLFW_KEY_C)
	{
		// 네 칸은 남겨 두어 지운 뒤에도 다시 클릭해서 만들 수 있다.
		for (auto& triangle : triangles)
		{
			triangle.active = false;
			triangle.tailCount = 0;
		}
		mode = STOP;
	}
	else if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, true);
	}
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

	double mx, my;
	glfwGetCursorPos(window, &mx, &my);
	ConvertMouse(window, mx, my);
	const int quadrant = ColideQuadrant(mx, my);

	Triangle triangle;
	triangle.active = true;
	triangle.quadrant = quadrant;
	triangle.vertex = InitVertex(static_cast<float>(mx), static_cast<float>(my),
		cor(gen), cor(gen), cor(gen));
	triangle.width = wid(gen);
	triangle.height = hgt(gen);
	triangle.speed = spd(gen);
	triangle.turn = cor(gen) < 0.5f ? -1.0f : 1.0f;

	float left, right, bottom, top;
	GetBounds(triangle, left, right, bottom, top);
	// 회전한 꼭짓점까지 사분면 안에 들어오도록 중심 위치를 조정한다.
	if (triangle.vertex.x < left) triangle.vertex.x = left;
	else if (triangle.vertex.x > right) triangle.vertex.x = right;
	if (triangle.vertex.y < bottom) triangle.vertex.y = bottom;
	else if (triangle.vertex.y > top) triangle.vertex.y = top;

	if (mode != STOP) InitMovement(triangle);
	triangles[quadrant - 1] = triangle;
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

int ColideQuadrant(double mx, double my)
{
	if (mx <= 0.0 && my >= 0.0) return 1;
	else if (mx > 0.0 && my >= 0.0) return 2;
	else if (mx <= 0.0 && my < 0.0) return 3;
	else return 4;
}

void GetBounds(const Triangle& triangle, float& left, float& right,
	float& bottom, float& top)
{
	// 중심에서 가장 먼 꼭짓점까지의 거리만큼 여백을 둔다.
	const float margin = sqrtf(triangle.width * triangle.width
		+ triangle.height * triangle.height);
	const bool leftSide = triangle.quadrant == 1 || triangle.quadrant == 3;
	const bool topSide = triangle.quadrant == 1 || triangle.quadrant == 2;
	left = (leftSide ? -1.0f : 0.0f) + margin / windowRatio;
	right = (leftSide ? 0.0f : 1.0f) - margin / windowRatio;
	bottom = (topSide ? 0.0f : -1.0f) + margin;
	top = (topSide ? 1.0f : 0.0f) - margin;
}

void InitMovement(Triangle& triangle)
{
	triangle.turning = false;
	triangle.tailCount = 0;
	const float direction = dir(gen);
	triangle.dx = cosf(direction);
	triangle.dy = sinf(direction);

	if (mode == HORIZONTAL || mode == VERTICAL)
	{
		triangle.dx = triangle.dx < 0.0f ? -1.0f : 1.0f;
		triangle.dy = triangle.dy < 0.0f ? -1.0f : 1.0f;
		if (mode == HORIZONTAL)
			triangle.angle = triangle.dx > 0.0f ? -pi / 2.0f : pi / 2.0f;
		else
			triangle.angle = atan2f(triangle.dy, triangle.dx * 0.4f) - pi / 2.0f;
	}
	else if (mode == BOUNCE)
	{
		triangle.angle = direction - pi / 2.0f;
	}
	else if (mode == SPIRAL)
	{
		float left, right, bottom, top;
		GetBounds(triangle, left, right, bottom, top);
		// 스파이럴은 각 사분면의 중앙에서 시작해 커졌다가 작아진다.
		triangle.spiralX = (left + right) / 2.0f;
		triangle.spiralY = (bottom + top) / 2.0f;
		triangle.maxRadius = (top - bottom) / 2.0f;
		const float radiusX = (right - left) * windowRatio / 2.0f;
		if (radiusX < triangle.maxRadius) triangle.maxRadius = radiusX;
		triangle.radius = 0.025f;
		triangle.radiusDirection = 1.0f;
		triangle.spiralAngle = direction;
		triangle.vertex.x = triangle.spiralX + triangle.radius * cosf(direction) / windowRatio;
		triangle.vertex.y = triangle.spiralY + triangle.radius * sinf(direction);
		const float vx = 0.015f * cosf(direction)
			- triangle.radius * triangle.turn * sinf(direction);
		const float vy = 0.015f * sinf(direction)
			+ triangle.radius * triangle.turn * cosf(direction);
		triangle.angle = atan2f(vy, vx) - pi / 2.0f;
		AddTail(triangle);
	}
}

void AddTail(Triangle& triangle)
{
	// 배열이 가득 차면 가장 오래된 점 하나만 지운다.
	if (triangle.tailCount == maxTail)
	{
		for (int i = 1; i < maxTail; ++i)
			triangle.tail[i - 1] = triangle.tail[i];
		--triangle.tailCount;
	}
	triangle.tail[triangle.tailCount] = InitVertex(
		triangle.vertex.x, triangle.vertex.y, 1.0f, 0.0f, 0.0f);
	++triangle.tailCount;
}

void StartAnime(float deltaTime)
{
	if (mode == STOP) return;

	for (auto& triangle : triangles)
	{
		if (!triangle.active) continue;
		float left, right, bottom, top;
		GetBounds(triangle, left, right, bottom, top);
		const float distance = triangle.speed * deltaTime;
		float moveX = 0.0f;
		float moveY = 0.0f;

		if (mode == SPIRAL)
		{
			const float angleSpeed = triangle.speed * 4.0f;
			const float radiusSpeed = angleSpeed * 0.015f;
			triangle.spiralAngle += triangle.turn * angleSpeed * deltaTime;
			if (triangle.spiralAngle > 2.0f * pi) triangle.spiralAngle -= 2.0f * pi;
			else if (triangle.spiralAngle < 0.0f) triangle.spiralAngle += 2.0f * pi;
			triangle.radius += triangle.radiusDirection * radiusSpeed * deltaTime;
			if (triangle.radius >= triangle.maxRadius)
			{
				triangle.radius = triangle.maxRadius;
				triangle.radiusDirection = -1.0f;
			}
			else if (triangle.radius <= 0.025f)
			{
				triangle.radius = 0.025f;
				triangle.radiusDirection = 1.0f;
			}

			const float c = cosf(triangle.spiralAngle);
			const float s = sinf(triangle.spiralAngle);
			triangle.vertex.x = triangle.spiralX + triangle.radius * c / windowRatio;
			triangle.vertex.y = triangle.spiralY + triangle.radius * s;
			// 반지름 변화와 회전을 더한 실제 이동 방향을 바라본다.
			moveX = triangle.radiusDirection * radiusSpeed * c
				- triangle.radius * triangle.turn * angleSpeed * s;
			moveY = triangle.radiusDirection * radiusSpeed * s
				+ triangle.radius * triangle.turn * angleSpeed * c;
			AddTail(triangle);
		}
		else if (mode == HORIZONTAL)
		{
			if (!triangle.turning)
			{
				triangle.vertex.x += triangle.dx * distance / windowRatio;
				if (triangle.vertex.x <= left || triangle.vertex.x >= right)
				{
					triangle.vertex.x = triangle.dx < 0.0f ? left : right;
					triangle.turning = true;
					if (triangle.vertex.y + triangle.dy * 0.15f < bottom
						|| triangle.vertex.y + triangle.dy * 0.15f > top)
						triangle.dy = -triangle.dy;
					triangle.targetY = triangle.vertex.y + triangle.dy * 0.15f;
				}
			}
			else
			{
				triangle.vertex.y += triangle.dy * distance;
				if ((triangle.dy > 0.0f && triangle.vertex.y >= triangle.targetY)
					|| (triangle.dy < 0.0f && triangle.vertex.y <= triangle.targetY))
				{
					triangle.vertex.y = triangle.targetY;
					triangle.turning = false;
					triangle.dx = -triangle.dx;
				}
			}
			moveX = triangle.turning ? 0.0f : triangle.dx;
			moveY = triangle.turning ? triangle.dy : 0.0f;
		}
		else
		{
			// 1은 임의 방향으로 튕기고, 3은 가파른 기울기로 지그재그 이동한다.
			const float vx = mode == VERTICAL ? triangle.dx * 0.4f : triangle.dx;
			triangle.vertex.x += vx * distance / windowRatio;
			triangle.vertex.y += triangle.dy * distance;
			if (triangle.vertex.x <= left)
			{
				triangle.vertex.x = left;
				triangle.dx = fabsf(triangle.dx);
			}
			else if (triangle.vertex.x >= right)
			{
				triangle.vertex.x = right;
				triangle.dx = -fabsf(triangle.dx);
			}
			if (triangle.vertex.y <= bottom)
			{
				triangle.vertex.y = bottom;
				triangle.dy = fabsf(triangle.dy);
			}
			else if (triangle.vertex.y >= top)
			{
				triangle.vertex.y = top;
				triangle.dy = -fabsf(triangle.dy);
			}
			moveX = mode == VERTICAL ? triangle.dx * 0.4f : triangle.dx;
			moveY = triangle.dy;
		}

		// 원래 위를 향하는 삼각형이므로 이동 방향에서 90도를 뺀다.
		triangle.angle = atan2f(moveY, moveX) - pi / 2.0f;
	}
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
		cerr << "Shader compilation failed: " << filePath << '\n' << errorLog << '\n';
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

GLuint makeShaderProgram()
{
	const GLuint vertexShader = compileShader(
		GL_VERTEX_SHADER, "GLSL_Pratice/Pratice_9/Pratice_9.vert");
	const GLuint fragmentShader = compileShader(
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_9/Pratice_9.frag");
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
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	// 꼬리선의 점들도 같은 VBO에 넣을 수 있도록 공간을 확보한다.
	glBufferData(GL_ARRAY_BUFFER, maxTail * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);
	glVertexAttribPointer(positionAttribute, 2, GL_FLOAT, GL_FALSE,
		5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(positionAttribute);
	glVertexAttribPointer(colorAttribute, 3, GL_FLOAT, GL_FALSE,
		5 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(colorAttribute);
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
		InitVertex(-1.0f, 0.0f, 0.3f, 0.6f, 0.9f),
		InitVertex(1.0f, 0.0f, 0.3f, 0.6f, 0.9f),
		InitVertex(0.0f, -1.0f, 0.3f, 0.6f, 0.9f),
		InitVertex(0.0f, 1.0f, 0.3f, 0.6f, 0.9f)
	};
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(axes), axes);
	glDrawArrays(GL_LINES, 0, 4);

	if (mode == SPIRAL)
	{
		for (const auto& triangle : triangles)
		{
			if (!triangle.active || triangle.tailCount < 2) continue;
			glBufferSubData(GL_ARRAY_BUFFER, 0,
				triangle.tailCount * sizeof(Vertex), triangle.tail);
			glDrawArrays(GL_LINE_STRIP, 0, triangle.tailCount);
		}
	}

	for (const auto& triangle : triangles)
	{
		if (!triangle.active) continue;
		const Vertex& center = triangle.vertex;
		Vertex vertices[] = {
			InitVertex(0.0f, triangle.height, center.r, center.g, center.b),
			InitVertex(-triangle.width, -triangle.height, center.r, center.g, center.b),
			InitVertex(triangle.width, -triangle.height, center.r, center.g, center.b)
		};
		const float c = cosf(triangle.angle);
		const float s = sinf(triangle.angle);
		for (int i = 0; i < 3; ++i)
		{
			const float x = vertices[i].x;
			const float y = vertices[i].y;
			// 각 꼭짓점을 중심 주위로 회전시킨 뒤 현재 위치로 옮긴다.
			vertices[i].x = center.x + (x * c - y * s) / windowRatio;
			vertices[i].y = center.y + x * s + y * c;
		}
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}
