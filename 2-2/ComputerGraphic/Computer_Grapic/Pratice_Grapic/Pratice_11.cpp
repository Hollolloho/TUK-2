#include "general.h"
#include "read_file.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/rotate_vector.hpp>
#include <cstddef>
#include <vector>
#include <random>
#include <algorithm>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const float shapeWidth = 0.05f;
const float shapeHeight = 0.05f;
float moveDuration = 0.3f;
const float effectDuration = 0.8f;
const float dist = 2.0f;
int bSize{};
float cell{};
int mainCol{};
int mainRow{};
int moveDirection{ 1 };
bool start = false;

GLuint shaderProgramID{};
GLuint triangleVao{};
GLuint triangleVbo{};
GLuint rectangleVao{};
GLuint rectangleVbo{};
GLuint mainVao{};
GLuint mainVbo{};
GLuint lineVao{};
GLuint lineVbo{};
GLuint effectVao{};
GLuint effectVbo{};
GLint alphaUniformLocation{ -1 };
GLint selectedUniformLocation{ -1 };

random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> cnt(25, 50);
uniform_real_distribution<float> cor(0.f, 1.f);

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void SetupVertexArray(GLuint vao, GLuint vbo);
void InitVertex();
void InitTriangleVertex(int count);
void InitRectangleVertex(int count);
void InitMainShape();
void InitLineVertex();
void DrawScene();
void DrawRect();
void DrawTriangle();
void DrawMain();
void StartAnime();
void Anime();

GLuint CompileShader(GLenum shaderType, const string& filePath);
GLuint makeShaderProgram();

enum Shape
{
	RECTANGLE,
	TRIANGLE,
	INVERTEDTRIANGLE
};

struct Vertex
{
	glm::vec2 pos{};
	glm::vec3 color{};
};

struct Triangle
{
	Shape shape;
	Vertex center{};
	float width{};  // 중심에서 좌우 가장자리까지의 거리
	float height{}; // 중심에서 위아래 가장자리까지의 거리
};

struct Rectangle
{
	Shape shape = RECTANGLE;
	Vertex center{};
	float width{};
	float height{};
};

struct MainShape
{
	Shape shape = RECTANGLE;
	Vertex center{};
	float width;
	float height;
};

struct CollisionEffect
{
	MainShape object; // 교환 전의 모양, 위치, 크기, 색을 보관한다.
	double startTime;
};

void ChangeShape(MainShape& protago, auto& obstacle);
bool ColisionShape(MainShape& protago);
void DrawShape(const auto& object, GLuint vao, GLuint vbo, GLenum mode = GL_TRIANGLES);
void DrawLine(const MainShape& object, float alpha);

vector<Vertex> lineVertices{};
vector<Triangle> triangles{};
vector<Rectangle> rectangles{};
MainShape protago{};
vector<glm::vec2> availableCells{};
vector<CollisionEffect> collisionEffects{};

int main()
{
	// 콘솔에서 크기를 입력받고 CPU의 정점 배열을 먼저 완성한다.
	InitLineVertex();

	if (lineVertices.empty())
		return -1;
	InitVertex();

	if (!glfwInit())
	{
		cerr << "GLFW initialization failed\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(
		windowWidth, windowHeight, "Practice 11", nullptr, nullptr);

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
	alphaUniformLocation = glGetUniformLocation(shaderProgramID, "uAlpha");

	while (!glfwWindowShouldClose(window))
	{
		StartAnime();
		DrawScene();
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteBuffers(1, &triangleVbo);
	glDeleteVertexArrays(1, &triangleVao);
	glDeleteBuffers(1, &rectangleVbo);
	glDeleteVertexArrays(1, &rectangleVao);
	glDeleteBuffers(1, &lineVbo);
	glDeleteVertexArrays(1, &lineVao);
	glDeleteBuffers(1, &effectVbo);
	glDeleteVertexArrays(1, &effectVao);
	glDeleteBuffers(1, &mainVbo);
	glDeleteVertexArrays(1, &mainVao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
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
		GL_VERTEX_SHADER, "GLSL_Pratice/Pratice_8/Pratice_8.vert");
	const GLuint fragmentShader = CompileShader(
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_11/Pratice_11.frag");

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
	// 여기서는 버퍼 생성과 정점 읽는 형식만 설정한다.
	glGenVertexArrays(1, &triangleVao);
	glGenBuffers(1, &triangleVbo);
	glGenVertexArrays(1, &rectangleVao);
	glGenBuffers(1, &rectangleVbo);
	glGenVertexArrays(1, &lineVao);
	glGenBuffers(1, &lineVbo);
	glGenVertexArrays(1, &mainVao);
	glGenBuffers(1, &mainVbo);
	glGenVertexArrays(1, &effectVao);
	glGenBuffers(1, &effectVbo);

	SetupVertexArray(mainVao, mainVbo);
	SetupVertexArray(triangleVao, triangleVbo);
	SetupVertexArray(rectangleVao, rectangleVbo);
	SetupVertexArray(lineVao, lineVbo);
	SetupVertexArray(effectVao, effectVbo);

	// 고정된 보드 선만 초기화할 때 한 번 업로드한다.
	glBindBuffer(GL_ARRAY_BUFFER, lineVbo);
	glBufferData(GL_ARRAY_BUFFER,
		lineVertices.size() * sizeof(Vertex), lineVertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void SetupVertexArray(GLuint vao, GLuint vbo)
{
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	// 같은 Vertex 형식을 쓰는 VAO는 이 설정을 공유한다.
	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, pos)));
	glEnableVertexAttribArray(positionAttribute);

	glVertexAttribPointer(colorAttribute, 3, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, color)));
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

	DrawMain();
	DrawTriangle();
	DrawRect();

	// 도형 위에 보드의 경계선을 그린다.
	glBindVertexArray(lineVao);
	glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lineVertices.size()));
	glBindVertexArray(0);
	Anime(); // 이동이 끝나도 남아 있는 충돌 효과는 매 프레임 갱신한다.
}

void DrawRect()
{
	for (const auto& it : rectangles)
		DrawShape(it, rectangleVao, rectangleVbo);
}

void DrawTriangle()
{
	for (const auto& it : triangles)
		DrawShape(it, triangleVao, triangleVbo);
}

void DrawMain()
{
	DrawShape(protago, mainVao, mainVbo);
}

void DrawShape(const auto& object, GLuint vao, GLuint vbo, GLenum mode)
{
	float minX = object.center.pos.x - object.width;
	float maxX = object.center.pos.x + object.width;
	float minY = object.center.pos.y - object.height;
	float maxY = object.center.pos.y + object.height;
	glm::vec3 color = object.center.color;

	vector<Vertex> vertices;

	if (object.shape == RECTANGLE && mode == GL_LINE_LOOP)
	{
		// 둘레 순서로 넣어야 사각형 내부에 대각선이 생기지 않는다.
		vertices.push_back({ glm::vec2(minX, minY), color });
		vertices.push_back({ glm::vec2(minX, maxY), color });
		vertices.push_back({ glm::vec2(maxX, maxY), color });
		vertices.push_back({ glm::vec2(maxX, minY), color });
	}
	else if (object.shape == RECTANGLE)
	{
		vertices.push_back({ glm::vec2(minX, minY), color });
		vertices.push_back({ glm::vec2(minX, maxY), color });
		vertices.push_back({ glm::vec2(maxX, minY), color });
		vertices.push_back({ glm::vec2(maxX, minY), color });
		vertices.push_back({ glm::vec2(minX, maxY), color });
		vertices.push_back({ glm::vec2(maxX, maxY), color });
	}
	else
	{
		vertices.push_back({ glm::vec2(minX, minY), color });
		vertices.push_back({ glm::vec2(object.center.pos.x, maxY), color });
		vertices.push_back({ glm::vec2(maxX, minY), color });

		if (object.shape == INVERTEDTRIANGLE)
		{
			for (Vertex& v : vertices)
			{
				glm::vec2 offset = v.pos - object.center.pos;
				v.pos = object.center.pos + glm::rotate(offset, glm::radians(180.0f));
			}
		}
	}

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_DYNAMIC_DRAW);
	glBindVertexArray(vao);
	glDrawArrays(mode, 0, static_cast<GLsizei>(vertices.size()));
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void DrawLine(const MainShape& object, float alpha)
{
	MainShape outline = object;
	outline.width *= 1.4f;
	outline.height *= 1.4f;

	glUniform1f(alphaUniformLocation, alpha);
	DrawShape(outline, effectVao, effectVbo, GL_LINE_LOOP);
	glUniform1f(alphaUniformLocation, 1.0f);
}

void Anime()
{
	double now = glfwGetTime();

	while (!collisionEffects.empty())
	{
		if (now - collisionEffects[0].startTime >= effectDuration)
			collisionEffects.erase(collisionEffects.begin());
		else
			break;
	}

	if (collisionEffects.empty())
		return;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	for (const auto& effect : collisionEffects)
	{
		float elapsedTime = static_cast<float>(now - effect.startTime);
		float alpha = 1.0f - elapsedTime / effectDuration;
		DrawLine(effect.object, alpha);
	}
	glDisable(GL_BLEND);
}

void InitVertex()
{
	// 두 도형이 공유할 빈 칸 목록. 주인공의 시작 칸 (0, 0)은 제외한다.
	for (int row = 0; row < bSize; ++row)
	{
		for (int col = 0; col < bSize; ++col)
		{
			if (col != 0 || row != 0)
			{
				availableCells.push_back(glm::vec2(col, row));
			}
		}
	}

	shuffle(availableCells.begin(), availableCells.end(), gen);

	int count = cnt(gen);

	if (static_cast<size_t>(count) > availableCells.size())
		count = static_cast<int>(availableCells.size());

	InitTriangleVertex(count / 2);
	InitRectangleVertex(count - count / 2);
	InitMainShape();
}
void InitLineVertex()
{
	cout << "Init BoardSize: ";
	if (!(cin >> bSize) || bSize <= 0)
	{
		cerr << "Board size must be a positive integer.\n";
		return;
	}

	cell = dist / bSize;

	vector<glm::vec2> lineX{};
	vector<glm::vec2> lineY{};

	lineVertices.clear();

	float step = dist / bSize;

	for (int i = 0; i <= bSize; ++i)
	{
		float pos = -1.f + step * i; // i번째 경계선 위치

		lineX.push_back(glm::vec2(pos, -1.0f));  // 아래 끝
		lineX.push_back(glm::vec2(pos, 1.0f));  // 위 끝

		lineY.push_back(glm::vec2(-1.0f, pos));  // 왼쪽 끝
		lineY.push_back(glm::vec2(1.0f, pos));  // 오른쪽 끝
	}

	// 좌표만 있는 lineX, lineY에 검은색을 붙여 같은 Vertex 형식으로 모은다.
	lineVertices.reserve(lineX.size() + lineY.size());
	for (const glm::vec2& pos : lineX)
		lineVertices.push_back(Vertex{ pos, glm::vec3(0.0f) });
	for (const glm::vec2& pos : lineY)
		lineVertices.push_back(Vertex{ pos, glm::vec3(0.0f) });
}


void InitTriangleVertex(int count)
{
	triangles.clear();
	triangles.reserve(count);

	for (int i = 0; i < count && !availableCells.empty(); ++i)
	{
		glm::ivec2 cellPos = availableCells.back();
		availableCells.pop_back(); // 사용한 칸은 목록에서 제거해 재사용하지 않는다.
		int col = cellPos.x;
		int row = cellPos.y;

		glm::vec2 posi = {
			-1.0f + (col + 0.5f) * cell,
			1.0f - (row + 0.5f) * cell };
		glm::vec3 color = { cor(gen), cor(gen), cor(gen) };

		Triangle triangle{};

		triangle.shape = (i % 2 == 0) ? INVERTEDTRIANGLE : TRIANGLE;
		triangle.center = { posi, color };
		triangle.height = cell / 4;
		triangle.width = cell / 4;
		triangles.push_back(triangle);
	}
}

void InitRectangleVertex(int count)
{
	rectangles.clear();
	rectangles.reserve(count);

	for (int i = 0; i < count && !availableCells.empty(); ++i)
	{
		glm::vec2 cellPos = availableCells.back();
		availableCells.pop_back();
		int col = cellPos.x;
		int row = cellPos.y;

		glm::vec2 posi = {
			-1.0f + (col + 0.5f) * cell,
			1.0f - (row + 0.5f) * cell };
		glm::vec3 color = { cor(gen), cor(gen), cor(gen) };

		Rectangle rectangle{};

		rectangle.center = { posi, color };
		rectangle.width = cell / 4;
		rectangle.height = cell / 4;

		rectangles.push_back(rectangle);
	}
}

void InitMainShape()
{
	collisionEffects.clear();
	glm::vec2 posi ={ - 1.0f + 0.5f * cell, 1.0f - 0.5f * cell };
	glm::vec3 color = { cor(gen), cor(gen), cor(gen) };

	protago.shape = RECTANGLE;
	protago.center = { posi, color };
	protago.height = cell / 4;
	protago.width = cell / 4;
	mainCol = 0;
	mainRow = 0;
	moveDirection = 1;
}

void StartAnime()
{
	if (start)
	{
		static double lastMoveTime = glfwGetTime();
		double now = glfwGetTime();
		double elapsedTime = now - lastMoveTime;

		if (elapsedTime >= moveDuration)
		{
			int nextCol = mainCol + moveDirection;
			if (nextCol >= 0 && nextCol < bSize)
			{
				mainCol = nextCol;
			}
			else
			{
				if (mainRow >= bSize - 1)
					return;

				++mainRow; // 행 끝에서는 가로 이동 없이 한 칸 내려간다.
				moveDirection = -moveDirection;
			}

			protago.center.pos = {
				-1.0f + (mainCol + 0.5f) * cell,
				1.0f - (mainRow + 0.5f) * cell };

			ColisionShape(protago);

			lastMoveTime = now;
		}
	}
}

bool ColisionShape(MainShape& protago)
{
	float protLf = protago.center.pos.x - protago.width;
	float protRt = protago.center.pos.x + protago.width;
	float protTop = protago.center.pos.y + protago.height;
	float protBottom = protago.center.pos.y - protago.height;

	for (auto& it : rectangles)
	{
		float leftSh = it.center.pos.x - it.width;
		float rightSh = it.center.pos.x + it.width;
		float topSh = it.center.pos.y + it.height;
		float bottomSh = it.center.pos.y - it.height;

		if (leftSh <= protRt && protLf <= rightSh
			&& bottomSh <= protTop && topSh >= protBottom)
		{
			collisionEffects.push_back({ protago, glfwGetTime() });
			ChangeShape(protago, it);
			return true;
		}
	}

	for (auto& it : triangles)
	{
		float leftSh = it.center.pos.x - it.width;
		float rightSh = it.center.pos.x + it.width;
		float topSh = it.center.pos.y + it.height;
		float bottomSh = it.center.pos.y - it.height;

		if (leftSh <= protRt && protLf <= rightSh
			&& bottomSh <= protTop && topSh >= protBottom)
		{
			collisionEffects.push_back({ protago, glfwGetTime() });
			ChangeShape(protago, it);
			return true;
		}
	}

	return false;
}

void ChangeShape(MainShape& protago, auto& obstacle)
{
	std::swap(protago.shape, obstacle.shape);
	std::swap(protago.center.color, obstacle.center.color);
}

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	if (key == GLFW_KEY_Q && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GLFW_TRUE);

	if (key == GLFW_KEY_EQUAL && action == GLFW_PRESS)
	{
		moveDuration -= 0.05f;

		if (moveDuration <= 0.05f)
		{
			moveDuration = 0.05f;
		}
	}

	if (key == GLFW_KEY_MINUS && action == GLFW_PRESS)
	{
		moveDuration += 0.05f;

		if (moveDuration >= 0.5f)
		{
			moveDuration = 0.5f;
		}
	}

	if (key == GLFW_KEY_S && action == GLFW_PRESS)
	{
		start = !start;
	}
}

void mouseButtonCallback(GLFWwindow*, int, int, int)
{
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
}
