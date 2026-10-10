#include "general.h"
#include "read_file.h"
#include <cstddef>
#include <exception>
#include <random>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====

const int windowWidth = 1200;
const int windowHeight = 800;
const float cubeSize = 0.35f; // 도형 좌표가 -1 ~ 1이므로 화면에 맞게 줄인다.
const float rotationX = 30.0f;
const float rotationY = 30.0f;
// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.frag";
bool drawRect = true;
bool drawPyramid = false;

struct Vertex
{
	glm::vec3 pos{};   // vec3는 x, y, z 세 성분을 가진다. 깊이 검사에 z도 필요하다.
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

struct FaceRange
{
	GLint first{};   // VBO에서 이 면의 첫 정점 위치.
	GLsizei count{}; // 이 면을 그리는 데 필요한 정점 개수.
};

vector<Vertex> rectVertices{}; // 육면체의 삼각형 정점을 직접 저장한다.
vector<Vertex> pyramidVertices{};
vector<Vertex> axisVertices{};
FaceRange cubeFaces[6]{};
FaceRange pyramidFaces[5]{};
bool visibleFaces[6]{ true, true, true, true, true, true };


const glm::vec3 pyramidFaceColors[5]{
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 1.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 1.0f, 1.0f, 0.0f }
};

// 육면체 면 순서: 위(+Y), 앞(+Z), 왼쪽(-X), 아래(-Y), 오른쪽(+X), 뒤(-Z).
const glm::vec3 faceColors[6]{
	{ 0.0f, 1.0f, 1.0f }, // 위: 청록
	{ 0.0f, 1.0f, 0.0f }, // 앞: 초록
	{ 0.0f, 0.0f, 1.0f }, // 왼쪽: 파랑
	{ 1.0f, 0.0f, 1.0f }, // 아래: 자홍
	{ 1.0f, 1.0f, 0.0f }, // 오른쪽: 노랑
	{ 1.0f, 0.0f, 0.0f }  // 뒤: 빨강
};
const int keyToFace[6]{ 2, 4, 5, 1, 3, 0 }; // 1~6 키를 육면체 면 번호로 연결한다.

mt19937 gen(random_device{}());

glm::mat4 projection(1.0f);
glm::mat4 rotation(1.0f); // mat4(1.0f)는 좌표를 바꾸지 않는 4x4 단위 행렬이다.
GLint transformLocation = -1;

GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint rectVao{};         // 정점을 어떻게 읽을지 기록하는 객체의 번호.
GLuint rectVbo{};         // GPU에 정점 데이터를 저장하는 버퍼의 번호.
GLuint axisVao{};
GLuint axisVbo{};
GLuint pyramidVao{};
GLuint pyramidVbo{};

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void InitRectVertex();
void InitPyramidVertex();
void InitAxisVertex();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode = GL_TRIANGLES);
void DrawScene();
void DrawRect();
void DrawPyramid();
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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 13", nullptr, nullptr);

	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	// 키 입력과 창 크기 변경 시 실행할 함수를 등록한다.
	glfwSetKeyCallback(window, keyCallback);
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
	framebufferSizeCallback(window, framebufferWidth, framebufferHeight);
	// 깊이 버퍼에 가장 가까운 표면의 깊이를 저장해 뒤쪽 면을 가린다.
	glEnable(GL_DEPTH_TEST);
	shaderProgramID = MakeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	InitVertex();
	InitVertexBuffer(); // GPU: VAO/VBO를 만들고 정점을 업로드한다.
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");

	// 직교 투영: x/y는 -1 ~ 1. z는 회전된 도형과 축을 담도록 -2 ~ 2로 잡는다.
	// 투영 행렬이 +z 방향을 화면 앞쪽으로 바꿔 깊이 검사가 올바르게 동작한다.
	projection = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -2.0f, 2.0f);
	// GLM은 각도를 라디안으로 받으므로 radians()로 도 단위를 바꾼다.
	rotation = glm::rotate(glm::mat4(1.0f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	// 최종 행렬은 Rx * Ry. 정점에는 오른쪽의 Y 회전부터 적용되고 X 회전이 이어진다.

	cout << "1: left (blue), 2: right (yellow), 3: back (red)\n"
		<< "4: front (green), 5: bottom (magenta), 6: top (cyan)\n"
		<< "7: pyramid front, 8: pyramid left, 9: pyramid right, 0: pyramid back\n"
		<< "C: two random faces, A: all faces, Q / Esc: quit\n";

	// 3. 입력 처리 -> 그리기 -> 화면 표시를 반복한다.
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents(); // 입력 이벤트를 처리하고 등록된 콜백을 실행한다.
		DrawScene();
		glfwSwapBuffers(window); // 뒤쪽 버퍼에 그린 결과를 화면에 표시한다.
	}

	// 4. 창을 닫기 전에 사용한 GPU 자원과 GLFW를 정리한다.
	glDeleteBuffers(1, &rectVbo);
	glDeleteVertexArrays(1, &rectVao);
	glDeleteBuffers(1, &axisVbo);
	glDeleteVertexArrays(1, &axisVao);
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

void InitRectVertex()
{
	rectVertices = {
		// 위(+Y): 청록. 정점 3개씩 삼각형 하나이다.
		{ {  1,  1, -1 }, faceColors[0] },
		{ { -1,  1, -1 }, faceColors[0] },
		{ { -1,  1,  1 }, faceColors[0] },

		{ {  1,  1, -1 }, faceColors[0] },
		{ { -1,  1,  1 }, faceColors[0] },
		{ {  1,  1,  1 }, faceColors[0] },

		// 앞(+Z): 초록.
		{ {  1, -1,  1 }, faceColors[1] },
		{ {  1,  1,  1 }, faceColors[1] },
		{ { -1,  1,  1 }, faceColors[1] },

		{ {  1, -1,  1 }, faceColors[1] },
		{ { -1,  1,  1 }, faceColors[1] },
		{ { -1, -1,  1 }, faceColors[1] },

		// 왼쪽(-X): 파랑.
		{ { -1, -1,  1 }, faceColors[2] },
		{ { -1,  1,  1 }, faceColors[2] },
		{ { -1,  1, -1 }, faceColors[2] },

		{ { -1, -1,  1 }, faceColors[2] },
		{ { -1,  1, -1 }, faceColors[2] },
		{ { -1, -1, -1 }, faceColors[2] },

		// 아래(-Y): 자홍.
		{ { -1, -1, -1 }, faceColors[3] },
		{ {  1, -1, -1 }, faceColors[3] },
		{ {  1, -1,  1 }, faceColors[3] },

		{ { -1, -1, -1 }, faceColors[3] },
		{ {  1, -1,  1 }, faceColors[3] },
		{ { -1, -1,  1 }, faceColors[3] },

		// 오른쪽(+X): 노랑.
		{ {  1, -1, -1 }, faceColors[4] },
		{ {  1,  1, -1 }, faceColors[4] },
		{ {  1,  1,  1 }, faceColors[4] },

		{ {  1, -1, -1 }, faceColors[4] },
		{ {  1,  1,  1 }, faceColors[4] },
		{ {  1, -1,  1 }, faceColors[4] },

		// 뒤(-Z): 빨강.
		{ { -1, -1, -1 }, faceColors[5] },
		{ { -1,  1, -1 }, faceColors[5] },
		{ {  1,  1, -1 }, faceColors[5] },

		{ { -1, -1, -1 }, faceColors[5] },
		{ {  1,  1, -1 }, faceColors[5] },
		{ {  1, -1, -1 }, faceColors[5] }
	};

	cubeFaces[0] = {  0, 6 };
	cubeFaces[1] = {  6, 6 };
	cubeFaces[2] = { 12, 6 };
	cubeFaces[3] = { 18, 6 };
	cubeFaces[4] = { 24, 6 };
	cubeFaces[5] = { 30, 6 };
}

void InitPyramidVertex()
{
	pyramidVertices = {
		// 앞(+Z): 파랑.
		{ {  1, -1,  1 }, pyramidFaceColors[0] },
		{ {  0,  1,  0 }, pyramidFaceColors[0] },
		{ { -1, -1,  1 }, pyramidFaceColors[0] },

		// 왼쪽(-X): 빨강.
		{ { -1, -1,  1 }, pyramidFaceColors[1] },
		{ {  0,  1,  0 }, pyramidFaceColors[1] },
		{ { -1, -1, -1 }, pyramidFaceColors[1] },

		// 바닥(-Y): 자홍. 삼각형 두 개로 적는다.
		{ { -1, -1, -1 }, pyramidFaceColors[2] },
		{ {  1, -1, -1 }, pyramidFaceColors[2] },
		{ {  1, -1,  1 }, pyramidFaceColors[2] },

		{ { -1, -1, -1 }, pyramidFaceColors[2] },
		{ {  1, -1,  1 }, pyramidFaceColors[2] },
		{ { -1, -1,  1 }, pyramidFaceColors[2] },

		// 오른쪽(+X): 초록.
		{ {  1, -1, -1 }, pyramidFaceColors[3] },
		{ {  0,  1,  0 }, pyramidFaceColors[3] },
		{ {  1, -1,  1 }, pyramidFaceColors[3] },

		// 뒤(-Z): 노랑.
		{ { -1, -1, -1 }, pyramidFaceColors[4] },
		{ {  0,  1,  0 }, pyramidFaceColors[4] },
		{ {  1, -1, -1 }, pyramidFaceColors[4] }
	};

	pyramidFaces[0] = {  0, 3 };
	pyramidFaces[1] = {  3, 3 };
	pyramidFaces[2] = {  6, 6 };
	pyramidFaces[3] = { 12, 3 };
	pyramidFaces[4] = { 15, 3 };
}

void InitAxisVertex()
{
	// GL_LINES는 정점 두 개씩 연결한다. 각 축은 원점을 지나 양쪽으로 뻗는다.
	axisVertices = {
		{ { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.4f, 0.4f } },
		{ {  1.0f, 0.0f, 0.0f }, { 1.0f, 0.4f, 0.4f } },
		{ { 0.0f, -1.0f, 0.0f }, { 0.4f, 0.8f, 0.4f } },
		{ { 0.0f,  1.0f, 0.0f }, { 0.4f, 0.8f, 0.4f } },
		{ { 0.0f, 0.0f, -1.0f }, { 0.4f, 0.4f, 1.0f } },
		{ { 0.0f, 0.0f,  1.0f }, { 0.4f, 0.4f, 1.0f } }
	};
}

void InitVertex()
{
	InitRectVertex();
	InitPyramidVertex();
	InitAxisVertex();
}

// ===== VAO / VBO: 생성 / 정점 형식 설정 / 데이터 업로드 =====

void InitVertexBuffer()
{
	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &rectVao);
	glGenBuffers(1, &rectVbo);
	SetupVertexArray(rectVao, rectVbo);
	UpdateVertexBuffer(rectVbo, rectVertices, GL_STATIC_DRAW);
	glGenVertexArrays(1, &axisVao);
	glGenBuffers(1, &axisVbo);
	SetupVertexArray(axisVao, axisVbo);
	UpdateVertexBuffer(axisVbo, axisVertices, GL_STATIC_DRAW);
	glGenVertexArrays(1, &pyramidVao);
	glGenBuffers(1, &pyramidVbo);
	SetupVertexArray(pyramidVao, pyramidVbo);
	UpdateVertexBuffer(pyramidVbo, pyramidVertices, GL_STATIC_DRAW);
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
		positionAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, pos)));
	// 3은 x/y/z의 개수이다. reinterpret_cast는 바이트 오프셋을 OpenGL 인자 형식으로 바꾼다.
	// VBO가 연결된 상태라서 이 값은 CPU 주소가 아니라 버퍼 안의 시작 위치로 해석된다.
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
	// 매 프레임 색뿐 아니라 이전 프레임의 깊이 기록도 지워야 한다.
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(shaderProgramID); // 이후 그리기에 사용할 셰이더 프로그램 선택.
	glm::mat4 axisTransform = projection * rotation;
	// uniform은 한 번의 그리기에 공통으로 쓰는 셰이더 변수이다.
	// value_ptr는 행렬 첫 원소의 주소를 준다. GL_FALSE는 행과 열을 뒤집지 않는다는 뜻이다.
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(axisTransform));
	DrawVertices(axisVao, static_cast<GLsizei>(axisVertices.size()), GL_LINES);
	if (drawRect) { DrawRect(); }

	if (drawPyramid) { DrawPyramid(); }
}

void DrawRect()
{
	// 행렬 곱은 오른쪽부터 적용한다: 크기 축소 -> 회전 -> 투영.
	glm::mat4 sceneTransform = projection * rotation;
	glm::mat4 scaleTransform = glm::scale(glm::mat4(1.0f), glm::vec3(cubeSize));
	glm::mat4 cubeTransform = sceneTransform * scaleTransform;
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(cubeTransform));
	glBindVertexArray(rectVao);
	for (int faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		if (visibleFaces[faceIndex])
			glDrawArrays(GL_TRIANGLES, cubeFaces[faceIndex].first, cubeFaces[faceIndex].count);
	}
	glBindVertexArray(0);
	// 뒷면 제거(GL_CULL_FACE)는 켜지 않는다. 한 면만 선택해도 양쪽에서 볼 수 있어야 한다.
}

void DrawPyramid()
{
	glm::mat4 sceneTransform = projection * rotation;
	glm::mat4 scaleTransform = glm::scale(glm::mat4(1.f), glm::vec3(cubeSize));
	glm::mat4 pyramidTransform = sceneTransform * scaleTransform;

	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(pyramidTransform));
	glBindVertexArray(pyramidVao);

	for (int faceIdx = 0; faceIdx < 5; ++faceIdx)
	{
		if (visibleFaces[faceIdx])
		{
			glDrawArrays(GL_TRIANGLES, pyramidFaces[faceIdx].first, pyramidFaces[faceIdx].count);
		}
	}
	glBindVertexArray(0);
}

// ===== 키 입력 / 창 크기 변경 =====

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	// 키를 처음 누른 순간만 처리한다. Q 또는 ESC를 누르면 창을 닫는다.
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		return;
	}
	if (key == GLFW_KEY_A)
	{
		for (int faceIndex = 0; faceIndex < 6; ++faceIndex)
			visibleFaces[faceIndex] = true;
		cout << "All six faces\n";
		return;
	}
	for (int i = 0; i < 6; ++i)
	{
		visibleFaces[i] = false;
	}
	if (key >= GLFW_KEY_1 && key <= GLFW_KEY_6)
	{
		drawRect = true;
		drawPyramid = false;
		// 숫자 키 코드가 연속이므로 '1'의 코드를 빼면 배열 위치 0~5를 얻는다.
		int keyIndex = key - GLFW_KEY_1;
		int selectedFaceIndex = keyToFace[keyIndex];
		visibleFaces[selectedFaceIndex] = true;
		cout << "Face key: " << keyIndex + 1 << '\n';
	}
	else if (key == GLFW_KEY_C)
	{
		int faceCount = 6;
		if (drawPyramid)
			faceCount = 5;
		int lastFaceIndex = faceCount - 1;
		uniform_int_distribution<int> randomFaceIndex(0, lastFaceIndex);
		int firstFaceIndex = randomFaceIndex(gen);
		int secondFaceIndex = randomFaceIndex(gen);
		while (secondFaceIndex == firstFaceIndex) // 같은 면을 골랐다면 두 번째 면만 다시 고른다.
			secondFaceIndex = randomFaceIndex(gen);
		visibleFaces[firstFaceIndex] = true;
		visibleFaces[secondFaceIndex] = true;
		cout << "Random faces: " << firstFaceIndex + 1 << ", " << secondFaceIndex + 1 << '\n';
	}
	else if (key == GLFW_KEY_T)
	{
		drawPyramid = true;
		drawRect = false;
		uniform_int_distribution<int> randomFaceIndex(0, 4);

		visibleFaces[2] = true;
		int idx = randomFaceIndex(gen);

		while (idx == 2)
		{
			idx = randomFaceIndex(gen);
		}

		visibleFaces[idx] = true;
	}
	else if (key == GLFW_KEY_7)
	{
		drawPyramid = true;
		drawRect = false;
		visibleFaces[0] = true;
	}
	else if (key == GLFW_KEY_8)
	{
		drawPyramid = true;
		drawRect = false;
		visibleFaces[1] = true;
	}
	else if (key == GLFW_KEY_9)
	{
		drawPyramid = true;
		drawRect = false;
		visibleFaces[3] = true;
	}
	else if (key == GLFW_KEY_0)
	{
		drawPyramid = true;
		drawRect = false;

		visibleFaces[4] = true;
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	// 중앙의 정사각형 영역을 사용하면 창을 늘려도 육면체가 옆으로 찌그러지지 않는다.
	int side = width < height ? width : height; // 조건 ? 참일 때 값 : 거짓일 때 값.
	glViewport((width - side) / 2, (height - side) / 2, side, side);
}


