#include "general.h"
#include "read_file.h"

#include <cstddef>
#include <exception>
#include <vector>
#include <array>
#include <random>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====
const int windowWidth = 1200;
const int windowHeight = 800;
const float widthRt = 0.15f;
const float heightRt = 0.1f;
const float duration = 0.1f;
const float maxStackY = 0.9f;
float elapsedTime{}; // R키로 초기화할 수 있는 애니메이션 누적 시간.

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.f, 1.f);


// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_10/Pratice_10.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_10/Pratice_10.frag";

enum Status
{
	DOWN,
	UP,
	ANIME,
	STOP
};

struct Vertex
{
	glm::vec2 pos{};   // 정점 하나의 위치: x, y.
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

struct Rectangle
{
	Vertex vtx; // 사각형의 중심 위치와 색상.
	Status stat;
	float width = widthRt;
	float height = heightRt;
	glm::vec2 target{}; // Enter를 눌렀을 때 정하는 쌓임 위치.
};

vector<Vertex> standardRect{};	// 선으로 그려지는 사각형 
vector<Vertex> dashedRect{}; // GL_LINES로 그리는 짧은 선분들의 정점.
array<Rectangle, 2> moveRect{};
vector<Vertex> vertices{}; // moveRect 두 사각형의 모서리 정점 8개.
vector<Rectangle> accumRects{}; // 누적되는 사각형 
glm::vec2 mousePos{};      // 마지막으로 클릭한 위치. OpenGL 좌표로 저장한다.

GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint rectVao{};	// 움직이는 사각형
GLuint rectVbo{};            
GLuint rectEbo{}; // 움직이는 사각형의 삼각형 인덱스.
GLuint stopRtVao{};	// 누적되는 사각형
GLuint stopRtVbo{};	
GLuint stopRtEbo{};
GLuint standardVao{}; // 파란색 긴 사각형
GLuint standardVbo{};             
GLuint dashedVao{};
GLuint dashedVbo{};

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void InitRect();
void InitStandard();
void InitDashedRect();
void UpdateMoveRectVertices();
void UpdateAccumRectVertices();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode = GL_TRIANGLES);
glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y);
void StartAnime(float deltaTime);
void MoveDown(Rectangle& rt);
void MoveUp(Rectangle& rt);
void AccumMove(Rectangle& rt);
bool CollisionCheck();
void ResetScene();
void DrawScene();
GLuint MakeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& filePath);

// ===== 프로그램 시작 / 창 생성 / 메인 루프 =====

int main()
{
	// 1. GLFW를 초기화하고 OpenGL 3.3 창을 만든다.
	if (!glfwInit())
	{
		cerr << "GLFW initialization failed\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(
		windowWidth, windowHeight, "Base Code", nullptr, nullptr);

	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	// 이 창에서 OpenGL 명령을 실행한다. 화면 갱신은 모니터 주기에 맞춘다.
	glfwSwapInterval(1);
	// 키 입력, 마우스 클릭, 창 크기 변경 시 실행할 함수를 등록한다.
	glfwSetKeyCallback(window, keyCallback);
	glfwSetMouseButtonCallback(window, mouseButtonCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

	glewExperimental = GL_TRUE;
	// 2. 컨텍스트를 만든 뒤 GLEW를 초기화해 OpenGL 함수들을 사용할 수 있게 한다.
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	int framebufferWidth{}, framebufferHeight{};
	// 실제 화면 버퍼의 픽셀 크기로 그릴 영역을 설정한다.
	glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
	glViewport(0, 0, framebufferWidth, framebufferHeight);
	shaderProgramID = MakeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	InitVertex();       // CPU: 정점의 위치와 색을 만든다.
	InitVertexBuffer(); // GPU: VAO/VBO를 만들고 정점을 업로드한다.

	double lastTime = glfwGetTime();
	// 3. 입력 처리 -> 애니메이션 갱신 -> 그리기 -> 화면 표시를 반복한다.
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents(); // 입력 이벤트를 처리하고 등록된 콜백을 실행한다.
		double now = glfwGetTime();
		float deltaTime = static_cast<float>(now - lastTime);
		lastTime = now;

		StartAnime(deltaTime);
		DrawScene();
		glfwSwapBuffers(window); // 뒤쪽 버퍼에 그린 결과를 화면에 표시한다.
	}

	// 4. 창을 닫기 전에 사용한 GPU 자원과 GLFW를 정리한다.
	glDeleteBuffers(1, &rectVbo);
	glDeleteBuffers(1, &rectEbo);
	glDeleteVertexArrays(1, &rectVao);
	glDeleteBuffers(1, &stopRtVbo);
	glDeleteBuffers(1, &stopRtEbo);
	glDeleteVertexArrays(1, &stopRtVao);
	glDeleteBuffers(1, &standardVbo);
	glDeleteVertexArrays(1, &standardVao);
	glDeleteBuffers(1, &dashedVbo);
	glDeleteVertexArrays(1, &dashedVao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}


// ===== 셰이더: 파일 읽기 / 컴파일 / 프로그램 연결 =====

// vertex 또는 fragment 셰이더 파일 하나를 컴파일한다. 실패하면 0을 반환한다.
GLuint CompileShader(GLenum shaderType, const string& filePath)
{
	string shaderSource;
	try
	{
		shaderSource = filetobuf(filePath);
	}
	catch (const exception& error)
	{
		cerr << error.what() << '\n';
		return 0;
	}
	const char* source = shaderSource.c_str();

	// 파일에서 읽은 소스 코드를 셰이더 객체에 전달하고 컴파일한다.
	const GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint success{};
	// 컴파일 결과를 확인하고 실패한 이유를 콘솔에 출력한다.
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


GLuint MakeShaderProgram()
{
	// vertex: 정점 위치 처리. fragment: 각 픽셀의 색 처리.
	const GLuint vertexShader = CompileShader(
		GL_VERTEX_SHADER, vertexShaderPath);
	const GLuint fragmentShader = CompileShader(
		GL_FRAGMENT_SHADER, fragmentShaderPath);

	if (vertexShader == 0 || fragmentShader == 0)
	{
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		return 0;
	}

	const GLuint shaderProgram = glCreateProgram();
	// 두 셰이더를 하나의 프로그램으로 연결한다.
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	// 연결 명령을 전달했으므로 개별 셰이더는 삭제를 요청한다.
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

// ===== 정점 생성: CPU 데이터 =====

void InitVertex()
{
	InitStandard();
	InitDashedRect();
	InitRect();
}

void InitStandard()	// 선으로만 그려지는 사각형
{
	standardRect.resize(8);

	glm::vec3 cor = { 0.255f, 0.443f, 0.612f };

	standardRect[0].pos = { -0.8f, -0.8f };
	standardRect[0].color = cor;

	standardRect[1].pos = { -0.8f, 0.8f };
	standardRect[1].color = cor;

	standardRect[2].pos = { -0.4f, 0.8f };
	standardRect[2].color = cor;

	standardRect[3].pos = { -0.4f,-0.8f };
	standardRect[3].color = cor;

	standardRect[4].pos = { -0.2f, -0.8f };
	standardRect[4].color = cor;

	standardRect[5].pos = { -0.2f, 0.8f };
	standardRect[5].color = cor;

	standardRect[6].pos = { 0.2f, 0.8f };
	standardRect[6].color = cor;

	standardRect[7].pos = { 0.2f, -0.8f };
	standardRect[7].color = cor;
}

void InitDashedRect()
{
	const float left = -0.9f, right = 0.3f;
	const float bottom = -0.15f, top = 0.15f;
	const glm::vec3 color = { 0.255f, 0.443f, 0.612f };
	const float dashLength = 0.02f; // 선분 길이
	const float gapLength = 0.02f;  // 선분 사이의 빈 공간.

	dashedRect.clear();
	// 아래쪽 / 위쪽 가로 점선.
	for (float x = left; x < right; x += dashLength + gapLength)
	{
		const float endX = glm::min(x + dashLength, right);
		dashedRect.push_back({ { x, bottom }, color });
		dashedRect.push_back({ { endX, bottom }, color });
		dashedRect.push_back({ { x, top }, color });
		dashedRect.push_back({ { endX, top }, color });
	}

	// 왼쪽 / 오른쪽 세로 점선.
	for (float y = bottom; y < top; y += dashLength + gapLength)
	{
		const float endY = glm::min(y + dashLength, top);
		dashedRect.push_back({ { left, y }, color });
		dashedRect.push_back({ { left, endY }, color });
		dashedRect.push_back({ { right, y }, color });
		dashedRect.push_back({ { right, endY }, color });
	}
}

void InitRect()	// 계속 왔다 갔다 하는 사각형
{
	moveRect = {};

	moveRect[0].vtx.pos = { -0.6f, 0.7f };
	moveRect[0].vtx.color = { cor(gen), cor(gen), cor(gen) };
	moveRect[0].stat = DOWN;
	
	moveRect[1].vtx.pos = { 0.f ,-0.7f };
	moveRect[1].vtx.color = { cor(gen), cor(gen), cor(gen) };
	moveRect[1].stat = UP;

}

// ===== VAO / VBO: 생성 / 정점 형식 설정 / 데이터 업로드 =====

void InitVertexBuffer()
{
	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &standardVao);
	glGenBuffers(1, &standardVbo);
	SetupVertexArray(standardVao, standardVbo);
	UpdateVertexBuffer(standardVbo, standardRect, GL_STATIC_DRAW);

	glGenVertexArrays(1, &dashedVao);
	glGenBuffers(1, &dashedVbo);
	SetupVertexArray(dashedVao, dashedVbo);
	UpdateVertexBuffer(dashedVbo, dashedRect, GL_STATIC_DRAW);

	glGenVertexArrays(1, &rectVao);
	glGenBuffers(1, &rectVbo);
	SetupVertexArray(rectVao, rectVbo);

	vertices.reserve(moveRect.size() * 4);
	UpdateMoveRectVertices();

	// 사각형마다 정점 4개를 삼각형 2개로 연결한다.
	const unsigned int indices[] = {
		0, 1, 2, 0, 2, 3, // 첫 번째 사각형: 정점 0~3.
		4, 5, 6, 4, 6, 7  // 두 번째 사각형: 정점 4~7.
	};

	// EBO 연결은 현재 바인딩한 VAO에 저장된다.
	glBindVertexArray(rectVao);
	glGenBuffers(1, &rectEbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rectEbo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
	glBindVertexArray(0);

	glGenVertexArrays(1, &stopRtVao);
	glGenBuffers(1, &stopRtVbo);
	SetupVertexArray(stopRtVao, stopRtVbo);
	glGenBuffers(1, &stopRtEbo);
	UpdateAccumRectVertices();
}

void UpdateMoveRectVertices()
{
	// 이전 정점을 지우고 현재 중심 좌표로 다시 만든다. 확보한 공간은 재사용한다.
	vertices.clear();
	for (const auto& it : moveRect)
	{
		float leftRt = it.vtx.pos.x - it.width;
		float rightRt = it.vtx.pos.x + it.width;
		float topRt = it.vtx.pos.y + it.height;
		float bottomRt = it.vtx.pos.y - it.height;

		// EBO에 맞는 순서: 좌하, 우하, 우상, 좌상.
		vertices.push_back({ { leftRt, bottomRt }, it.vtx.color });
		vertices.push_back({ { rightRt, bottomRt }, it.vtx.color });
		vertices.push_back({ { rightRt, topRt }, it.vtx.color });
		vertices.push_back({ { leftRt, topRt }, it.vtx.color });
	}
	UpdateVertexBuffer(rectVbo, vertices, GL_DYNAMIC_DRAW);
}

void UpdateAccumRectVertices()
{
	vector<Vertex> data;
	vector<unsigned int> indices;
	data.reserve(accumRects.size() * 4);
	indices.reserve(accumRects.size() * 6);

	for (const auto& rt : accumRects)
	{
		const unsigned int base = static_cast<unsigned int>(data.size());
		const float left = rt.vtx.pos.x - rt.width;
		const float right = rt.vtx.pos.x + rt.width;
		const float bottom = rt.vtx.pos.y - rt.height;
		const float top = rt.vtx.pos.y + rt.height;

		data.push_back({ { left, bottom }, rt.vtx.color });
		data.push_back({ { right, bottom }, rt.vtx.color });
		data.push_back({ { right, top }, rt.vtx.color });
		data.push_back({ { left, top }, rt.vtx.color });
		indices.insert(indices.end(), {
			base, base + 1, base + 2, base, base + 2, base + 3
		});
	}

	UpdateVertexBuffer(stopRtVbo, data, GL_DYNAMIC_DRAW);
	glBindVertexArray(stopRtVao);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, stopRtEbo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
		indices.size() * sizeof(unsigned int), indices.data(), GL_DYNAMIC_DRAW);
	glBindVertexArray(0);
}

void SetupVertexArray(GLuint targetVao, GLuint targetVbo)
{
	// 셰이더 입력 이름과 정점 구조의 각 멤버를 연결한다.
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");

	glBindVertexArray(targetVao);
	glBindBuffer(GL_ARRAY_BUFFER, targetVbo);

	// sizeof(Vertex): 정점 하나의 크기. offsetof: 해당 멤버의 시작 위치.
	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, pos)));
	glEnableVertexAttribArray(positionAttribute);

	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, color)));
	glEnableVertexAttribArray(colorAttribute);

	// 현재 선택만 해제하며 VAO에 저장한 설정은 유지된다.
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage)
{
	// 선택한 VBO에 벡터의 데이터를 복사한다. 데이터가 바뀌었을 때 다시 호출한다.
	// STATIC_DRAW: 거의 바뀌지 않는 데이터. DYNAMIC_DRAW: 자주 갱신하는 데이터.
	// .data(): 첫 정점의 주소. size() * sizeof(Vertex): 복사할 전체 바이트 수.
	glBindBuffer(GL_ARRAY_BUFFER, targetVbo);
	glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), usage);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ===== 그리기: 그릴 VAO 선택 / 화면 갱신 =====

void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode)
{
	// 삼각형: GL_TRIANGLES, 선분: GL_LINES, 닫힌 윤곽선: GL_LINE_LOOP.
	// 윤곽선 정점은 도형의 둘레 순서로 넣는다.
	glBindVertexArray(targetVao);
	glDrawArrays(mode, 0, count);
	glBindVertexArray(0);
}

void DrawScene()
{
	// 이전 프레임을 흰색으로 지운다.
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	glUseProgram(shaderProgramID); // 이후 그리기에 사용할 셰이더 프로그램 선택.

	// 각 테두리의 정점 4개를 별도의 닫힌 선으로 그린다.
	glBindVertexArray(standardVao);
	glDrawArrays(GL_LINE_LOOP, 0, 4);
	glDrawArrays(GL_LINE_LOOP, 4, 4);

	// 정점 0~1, 2~3, ...을 연결해 점선 사각형을 그린다.
	DrawVertices(dashedVao, static_cast<GLsizei>(dashedRect.size()), GL_LINES);

	// 누적된 사각형: 도형 하나당 정점 4개, 인덱스 6개.
	glBindVertexArray(stopRtVao);
	glDrawElements(GL_TRIANGLES,
		static_cast<GLsizei>(accumRects.size() * 6), GL_UNSIGNED_INT, nullptr);

	// 아직 이동 중인 도형만 그린다. STOP 도형은 accumRects에서 그린다.
	glBindVertexArray(rectVao);
	for (size_t i = 0; i < moveRect.size(); ++i)
	{
		if (moveRect[i].stat == STOP) continue;
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT,
			reinterpret_cast<void*>(i * 6 * sizeof(unsigned int)));
	}
	glBindVertexArray(0);
}

// ===== 애니메이션: 시간에 따른 데이터 변경 =====

void StartAnime(float deltaTime)
{
	elapsedTime += deltaTime;

	if (elapsedTime < duration) return;

	else if (elapsedTime >= duration)
	{
		elapsedTime = 0.f;

		for (auto& it : moveRect)
		{
			if (it.stat == UP)
			{
				MoveUp(it);
			}
			else if (it.stat == DOWN)
			{
				MoveDown(it);
			}
			else if (it.stat == ANIME)
			{
				AccumMove(it);
			}
		}
		// 한 도형이 먼저 도착해도 다른 도형의 이동을 끝까지 유지한다.
		if (moveRect[0].stat == STOP && moveRect[1].stat == STOP)
			InitRect();
		UpdateMoveRectVertices(); // 변경한 중심 좌표를 화면에 반영한다.
	}
}

void MoveUp(Rectangle& rt)
{
	Vertex nextVt{};
	nextVt.pos.y = rt.vtx.pos.y + 0.05f;

	if (nextVt.pos.y < 0.7f)
	{
		rt.vtx.pos.y = nextVt.pos.y;
	}
	else if (nextVt.pos.y >= 0.7f)
	{
		rt.vtx.pos.y = 0.7f;
		rt.stat = DOWN;
	}
}

void AccumMove(Rectangle& rt)
{
	if (rt.stat != ANIME) return;

	// 목표는 이동 중에 바꾸지 않는다. 각 축을 최대 0.05씩 이동한다.
	const glm::vec2 remaining = rt.target - rt.vtx.pos;
	rt.vtx.pos += glm::clamp(remaining, glm::vec2(-0.05f), glm::vec2(0.05f));

	if (glm::length(rt.target - rt.vtx.pos) < 0.00001f)
	{
		rt.vtx.pos = rt.target;
		rt.stat = STOP; // 도착 후 다시 추가되지 않도록 이동을 끝낸다.
		accumRects.push_back(rt);
		UpdateAccumRectVertices();
	}
}

void MoveDown(Rectangle& rt)
{
	Vertex nextVt{};
	nextVt.pos.y = rt.vtx.pos.y - 0.05f;

	if (nextVt.pos.y > -0.7f)
	{
		rt.vtx.pos.y = nextVt.pos.y;
	}
	else if (nextVt.pos.y <= -0.7f)
	{
		rt.vtx.pos.y = -0.7f;
		rt.stat = UP;
	}
}


// ===== 콜백 / 마우스 좌표 변환 =====

glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y)
{
	int width{}, height{};
	glfwGetWindowSize(window, &width, &height);
	if (width <= 0 || height <= 0)
		return glm::vec2(0.0f);

	// 창의 픽셀 좌표를 OpenGL 좌표(-1 ~ 1)로 바꾼다. y 방향은 반대이다.
	return {
		static_cast<float>(2.0 * x / width - 1.0),
		static_cast<float>(1.0 - 2.0 * y / height)
	};
}

void ResetScene()
{
	accumRects.clear();
	elapsedTime = 0.0f;
	InitRect();
	UpdateAccumRectVertices();
	UpdateMoveRectVertices();
}

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	// 키를 처음 누른 순간만 처리한다. Q 또는 ESC를 누르면 창을 닫는다.
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);

	if (key == GLFW_KEY_R)
	{
		ResetScene();
	}

	if (key == GLFW_KEY_ENTER)
	{
		CollisionCheck();
	}
}

bool CollisionCheck()
{
	const float left = -0.9f, right = 0.3f;
	const float bottom = -0.15f, top = 0.15f;

	for (const auto& it : moveRect)
	{
		if (it.stat != UP && it.stat != DOWN) return false;

		if (it.vtx.pos.x - it.width < left ||
			it.vtx.pos.x + it.width > right ||
			it.vtx.pos.y - it.height < bottom ||
			it.vtx.pos.y + it.height > top)
		{
			return false;
		}
	}

	// 오른쪽에 가까운 사각형이 아래에, 뒤따르는 사각형이 그 위에 놓인다.
	const size_t first = moveRect[0].vtx.pos.x > moveRect[1].vtx.pos.x ? 0 : 1;
	const array<size_t, 2> order = { first, 1 - first };
	float stackTop = accumRects.empty()
		? -0.9f
		: accumRects.back().vtx.pos.y + accumRects.back().height;

	// 두 사각형 모두 놓을 공간이 있어야 상태를 함께 변경한다.
	float requiredTop = stackTop;
	for (const auto& rt : moveRect)
		requiredTop += rt.height * 2.0f;
	if (requiredTop > maxStackY + 0.00001f) return false;

	for (size_t index : order)
	{
		auto& rt = moveRect[index];
		rt.target = { 0.8f, stackTop + rt.height };
		stackTop += rt.height * 2.0f;
		rt.stat = ANIME;
	}

	return true;
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
	// 왼쪽 마우스를 누른 순간의 좌표를 가져온다.
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		double x{}, y{};
		glfwGetCursorPos(window, &x, &y);
		mousePos = ConvertMouse(window, x, y);
		// mousePos를 사용해 클릭한 도형 등을 검사한다.
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	// 창의 화면 버퍼 크기가 바뀌면 OpenGL이 그릴 영역도 바꾼다.
	glViewport(0, 0, width, height);
}
