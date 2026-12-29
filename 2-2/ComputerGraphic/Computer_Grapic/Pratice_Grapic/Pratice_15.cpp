#include "general.h"
#include "read_file.h"

#include <cstddef>
#include <exception>
#include <vector>
#include <random>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====

const int windowWidth = 1200;
const int windowHeight = 1200;
const float rotationX = 30.0f;
const float rotationY = 30.0f;
const float rotationSpeed = 60.0f;
// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.frag";
const glm::vec3 faceColors[6]{
	{ 0.0f, 1.0f, 1.0f }, // 위: 청록
	{ 0.0f, 1.0f, 0.0f }, // 앞: 초록
	{ 0.0f, 0.0f, 1.0f }, // 왼쪽: 파랑
	{ 1.0f, 0.0f, 1.0f }, // 아래: 자홍
	{ 1.0f, 1.0f, 0.0f }, // 오른쪽: 노랑
	{ 1.0f, 0.0f, 0.0f }  // 뒤: 빨강
};

const glm::vec3 pyramidFaceColors[5]{
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 1.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 1.0f, 1.0f, 0.0f }
};

bool state[1]{ false };	// 0은 은면제거
bool drawing[2]{ true, false };	// 0은 rect, 1은 pyramid
// 0번은 1번 2번 face, 1번은 1번 4번, 2번은 2번 5번, 3번은 4번 5번
bool selectEdge[4]{ false };	
bool startRotateY = false;
bool startRotateZ = false;
bool openFrontFace = false;
float frontFaceAngle = 0.0f;
float originScale = 1.f;
bool frontFaceOpening = true;
bool rotationSide = false;
bool scaleDown = false;
bool scaleUp = false;
bool twoFaceSelect = false;
bool startTwoFaceRotate = false;
bool twoFaceOrbitSelect = false;
bool activeOrbit = false;
bool fourFaceSelect = false;
bool startFourFaceOrbit = false;
bool orbitTopandBottom = false;
bool topBottomOrbitSelect = false;
float twoFaceAngle = 0.0f;
float orbitAngle = 0.0f;
float orbitTopAngle = 0.f;
float fourFaceOrbitAngle = 0.f;

struct Vertex
{
	glm::vec3 pos{};   // 정점 하나의 위치: x, y, z
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

struct FaceRange
{
	GLint first{};   // VBO에서 이 면의 첫 정점 위치.
	GLsizei count{}; // 이 면을 그리는 데 필요한 정점 개수.
};

vector<Vertex> rectVertices{}; // CPU에서 만드는 정점 목록.
vector<Vertex> axisVertices{};
vector<Vertex> pyramidVertices{};
FaceRange cubeFaces[6]{};
FaceRange pyramidFaces[5]{};

// 변환 행렬
glm::mat4 projection(1.0f);
glm::mat4 rotation(1.0f); // mat4(1.0f)는 좌표를 바꾸지 않는 4x4 단위 행렬이다.
glm::mat4 axisRotation(1.0f);
glm::mat4 topRotation(1.f);
glm::mat4 openFaceRotation(1.f);
glm::mat4 rotateSide(1.f);
glm::mat4 scaleMat(1.f);
glm::mat4 twoFaceRotation(1.f);
glm::mat4 orbitMat(1.f);
glm::mat4 fourFaceOrbitRotation(1.f);
glm::mat4 orbitTopMat(1.f);
GLuint transformLocation = -1;	// 행렬을 어느 변수에 전달할지 알려줌 (uniform에 알려줌)

//마우스 좌표
glm::vec2 mousePos{};

GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint axisVao{};             // 정점을 어떻게 읽을지 기록하는 객체의 번호.
GLuint axisVbo{};             // GPU에 정점 데이터를 저장하는 버퍼의 번호.
GLuint rectVao{};
GLuint rectVbo{};
GLuint pyramidVao{};
GLuint pyramidVbo{};
// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void InitAxis();
void InitRect();
void InitPyramid();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode = GL_TRIANGLES);
glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y);
void StartAnime(float elapsedTime);
void DrawScene();
void DrawRect();
void DrawPyramid();
void RotationYShape(float elapsedTime);
void RotationTopZ(float elapsedTime);
void OpenFront(float elapsedTime);
void RotationSide(float elapsedTime);
void ScaleSizeDown(float elapsedTime);
void ScaleSizeUp(float elapsedTime);
void TwoFaceRotate(float elapsedTime);
void OrbitShape(float elapsedTime);
void OrbitFourFaces(float elapsedTime);
void OrbitTopBottom(float elapsedTime);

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
		windowWidth, windowHeight, "Pratice_15", nullptr, nullptr);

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
	//glEnable(GL_DEPTH_TEST);
	//glCullFace(GL_BACK);
	shaderProgramID = MakeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	InitVertex();       // CPU: 정점의 위치와 색을 만든다.
	InitVertexBuffer(); // GPU: VAO/VBO를 만들고 정점을 업로드한다.

	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	axisRotation = rotation;

	double previousTime = glfwGetTime();
	// 3. 입력 처리 -> 애니메이션 갱신 -> 그리기 -> 화면 표시를 반복한다.
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents(); // 입력 이벤트를 처리하고 등록된 콜백을 실행한다.
		double currentTime = glfwGetTime();
		float elapsedTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(elapsedTime);
		DrawScene();
		glfwSwapBuffers(window); // 뒤쪽 버퍼에 그린 결과를 화면에 표시한다.
	}

	// 4. 창을 닫기 전에 사용한 GPU 자원과 GLFW를 정리한다.
	glDeleteBuffers(1, &axisVbo);
	glDeleteVertexArrays(1, &axisVao);
	glDeleteBuffers(1, &rectVbo);
	glDeleteVertexArrays(1, &rectVao);
	glDeleteBuffers(1, &pyramidVbo);
	glDeleteVertexArrays(1, &pyramidVao);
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
	InitAxis();
	InitRect();
	InitPyramid();
}

void InitAxis()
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

void InitRect()
{
	rectVertices = {
		// 위(+Y): 청록. 정점 3개씩 삼각형 하나이다.
		{ {  1,  1, -1 }, faceColors[0] },
		{ { -1,  1, -1 }, faceColors[1] },
		{ { -1,  1,  1 }, faceColors[2] },

		{ {  1,  1, -1 }, faceColors[0] },
		{ { -1,  1,  1 }, faceColors[2] },
		{ {  1,  1,  1 }, faceColors[3] },

		// 앞(+Z)
		{ {  1, -1,  1 }, faceColors[1] },
		{ {  1,  1,  1 }, faceColors[2] },
		{ { -1,  1,  1 }, faceColors[3] },

		{ {  1, -1,  1 }, faceColors[1] },
		{ { -1,  1,  1 }, faceColors[3] },
		{ { -1, -1,  1 }, faceColors[4] },

		// 왼쪽(-X)
		{ { -1, -1,  1 }, faceColors[2] },
		{ { -1,  1,  1 }, faceColors[3] },
		{ { -1,  1, -1 }, faceColors[4] },

		{ { -1, -1,  1 }, faceColors[2] },
		{ { -1,  1, -1 }, faceColors[4] },
		{ { -1, -1, -1 }, faceColors[5] },

		// 아래(-Y): 자홍.
		{ { -1, -1, -1 }, faceColors[3] },
		{ {  1, -1, -1 }, faceColors[4] },
		{ {  1, -1,  1 }, faceColors[5] },

		{ { -1, -1, -1 }, faceColors[3] },
		{ {  1, -1,  1 }, faceColors[5] },
		{ { -1, -1,  1 }, faceColors[0] },

		// 오른쪽(+X): 노랑.
		{ {  1, -1, -1 }, faceColors[4] },
		{ {  1,  1, -1 }, faceColors[5] },
		{ {  1,  1,  1 }, faceColors[0] },

		{ {  1, -1, -1 }, faceColors[4] },
		{ {  1,  1,  1 }, faceColors[0] },
		{ {  1, -1,  1 }, faceColors[1] },

		// 뒤(-Z): 빨강.
		{ { -1, -1, -1 }, faceColors[5] },
		{ { -1,  1, -1 }, faceColors[0] },
		{ {  1,  1, -1 }, faceColors[1] },

		{ { -1, -1, -1 }, faceColors[5] },
		{ {  1,  1, -1 }, faceColors[1] },
		{ {  1, -1, -1 }, faceColors[2] }
	};

	cubeFaces[0] = { 0, 6 };
	cubeFaces[1] = { 6, 6 };
	cubeFaces[2] = { 12, 6 };
	cubeFaces[3] = { 18, 6 };
	cubeFaces[4] = { 24, 6 };
	cubeFaces[5] = { 30, 6 };
}

void InitPyramid()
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

	pyramidFaces[0] = { 0, 3 };
	pyramidFaces[1] = { 3, 3 };
	pyramidFaces[2] = { 6, 6 };
	pyramidFaces[3] = { 12, 3 };
	pyramidFaces[4] = { 15, 3 };
}
// ===== VAO / VBO: 생성 / 정점 형식 설정 / 데이터 업로드 =====

void InitVertexBuffer()
{
	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &axisVao);
	glGenBuffers(1, &axisVbo);
	SetupVertexArray(axisVao, axisVbo);
	UpdateVertexBuffer(axisVbo, axisVertices, GL_STATIC_DRAW);
	glGenVertexArrays(1, &rectVao);
	glGenBuffers(1, &rectVbo);
	SetupVertexArray(rectVao, rectVbo);
	UpdateVertexBuffer(rectVbo, rectVertices, GL_STATIC_DRAW);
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
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	if (state[0])
	{
		glEnable(GL_DEPTH_TEST);
		// glEnable(GL_CULL_FACE);
	}
	else
	{
		glDisable(GL_DEPTH_TEST);
		//glDisable(GL_CULL_FACE);
	}
	glUseProgram(shaderProgramID); // 이후 그리기에 사용할 셰이더 프로그램 선택.
	// 실습에 맞는 도형 그리기 코드를 여기에 작성한다.
	glm::mat4 axisTransform = projection * axisRotation;
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(axisTransform));
	DrawVertices(axisVao, static_cast<GLsizei>(axisVertices.size()), GL_LINES);

	if (drawing[0]) { DrawRect(); }
	else if (drawing[1]) { DrawPyramid(); }

}

void DrawRect()
{
	
	glm::mat4 sceneTransform = projection * rotation;
	glm::mat4 scaleTransform = glm::scale(glm::mat4(1.f), glm::vec3(0.35f));
	glBindVertexArray(rectVao);

	for (int idx = 0; idx < 6; ++idx)
	{
		glm::mat4 cubeTransform = sceneTransform * scaleTransform;
		if (fourFaceSelect)
		{
			if (topBottomOrbitSelect)
			{
				if (idx == 0 || idx == 1 || idx == 3 || idx == 5)
				{
					cubeTransform = cubeTransform * orbitTopMat;
				}
			}
			else
			{
				if (idx == 1 || idx == 2 || idx == 4 || idx == 5)
				{
					cubeTransform = cubeTransform * fourFaceOrbitRotation;
				}
			}
		}
		else if (!twoFaceSelect)
		{
			if (idx == 0)
			{
				glm::vec3 top(0.f, 1.f, 0.f);
				glm::mat4 moveTransform = glm::translate(glm::mat4(1.f), -top);
				glm::mat4 moveBack = glm::translate(glm::mat4(1.f), top);
				cubeTransform = cubeTransform * moveBack * topRotation * moveTransform;
			}
			if (idx == 1)
			{
				glm::vec3 hinge(0.f, 1.f, 1.f);
				glm::mat4 moveTransform = glm::translate(glm::mat4(1.f), -hinge);
				glm::mat4 moveBack = glm::translate(glm::mat4(1.f), hinge);
				cubeTransform = cubeTransform * moveBack * openFaceRotation * moveTransform;
			}
			if (idx == 2)
			{
				cubeTransform = cubeTransform * rotateSide;
			}
			if (idx == 5)
			{
				cubeTransform = cubeTransform * scaleMat;
			}
		}
		else if (twoFaceSelect)
		{
			for (int i = 0; i < 4; ++i)
			{
				if (selectEdge[i])
				{
					int firstFaceIndex = -1;
					int secondFaceIndex = -1;
					glm::vec3 hinge(0.f);
					if (i == 0)
					{
						firstFaceIndex = 1;
						secondFaceIndex = 2;
						hinge = glm::vec3(-1.f, 0.f, 1.f);
					}
					else if (i == 1)
					{
						firstFaceIndex = 1;
						secondFaceIndex = 4;
						hinge = glm::vec3(1.f, 0.f, 1.f);
					}
					else if (i == 2)
					{
						firstFaceIndex = 2;
						secondFaceIndex = 5;
						hinge = glm::vec3(-1.f, 0.f, -1.f);
					}
					else if (i == 3)
					{
						firstFaceIndex = 4;
						secondFaceIndex = 5;
						hinge = glm::vec3(1.f, 0.f, -1.f);
					}
					if (idx == firstFaceIndex || idx == secondFaceIndex)
					{
						if (twoFaceOrbitSelect)
						{
							float faceOrbitAngle = orbitAngle;
							if (i == 0 || i == 2)
							{
								faceOrbitAngle = -faceOrbitAngle;
							}
							if (idx == secondFaceIndex)
							{
								faceOrbitAngle = -faceOrbitAngle;
							}
							glm::mat4 faceOrbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(faceOrbitAngle), glm::vec3(0.f, 1.f, 0.f));
							cubeTransform = cubeTransform * faceOrbitRotation;
						}
						else
						{
							glm::mat4 moveTransform = glm::translate(glm::mat4(1.f), -hinge);
							glm::mat4 moveBack = glm::translate(glm::mat4(1.f), hinge);
							cubeTransform = cubeTransform * moveBack * twoFaceRotation * moveTransform;
						}
					}
					break;
				}
			}
		}
		glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(cubeTransform));
		glDrawArrays(GL_TRIANGLES, cubeFaces[idx].first, cubeFaces[idx].count);
	}
	glBindVertexArray(0);
}

void DrawPyramid()
{
	glm::mat4 sceneTransform = projection * rotation;
	glm::mat4 scaleTransform = glm::scale(glm::mat4(1.f), glm::vec3(0.35f));
	glm::mat4 cubeTransform = sceneTransform * scaleTransform;

	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(cubeTransform));
	glBindVertexArray(pyramidVao);

	for (int idx = 0; idx < 5; ++idx)
	{
		glDrawArrays(GL_TRIANGLES, pyramidFaces[idx].first, pyramidFaces[idx].count);
	}
	glBindVertexArray(0);
}

// ===== 애니메이션: 시간에 따른 데이터 변경 =====

void StartAnime(float elapsedTime)
{
	if (startRotateY) { RotationYShape(elapsedTime); }
	if (startRotateZ) { RotationTopZ(elapsedTime); }
	if (openFrontFace) { OpenFront(elapsedTime); }
	if (rotationSide) { RotationSide(elapsedTime); }
	if (scaleDown) { ScaleSizeDown(elapsedTime); }
	if (scaleUp) { ScaleSizeUp(elapsedTime); }
	if (twoFaceSelect && startTwoFaceRotate) { TwoFaceRotate(elapsedTime); }
	if (twoFaceSelect && activeOrbit) { OrbitShape(elapsedTime); }
	if (fourFaceSelect && startFourFaceOrbit) { OrbitFourFaces(elapsedTime); }
	if (fourFaceSelect && orbitTopandBottom) { OrbitTopBottom(elapsedTime); }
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

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	// 키를 처음 누른 순간만 처리한다. Q를 누르면 창을 닫는다.
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_Q)
		glfwSetWindowShouldClose(window, GLFW_TRUE);

	else if (key == GLFW_KEY_P)
	{
		drawing[0] = !drawing[0];
		drawing[1] = !drawing[0];
	}
	else if (key == GLFW_KEY_H) { state[0] = !state[0]; }
	else if (key == GLFW_KEY_Y)
	{
		startRotateY = !startRotateY;
	}
	else if (key == GLFW_KEY_R)
	{
		rotation = axisRotation;
		startRotateY = false;
		openFrontFace = false;
		frontFaceAngle = 0.0f;
		frontFaceOpening = true;
		openFaceRotation = glm::mat4(1.0f);
		twoFaceSelect = false;
		startTwoFaceRotate = false;
		twoFaceAngle = 0.0f;
		twoFaceRotation = glm::mat4(1.0f);
		twoFaceOrbitSelect = false;
		activeOrbit = false;
		orbitAngle = 0.0f;
		orbitMat = glm::mat4(1.0f);
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		fourFaceOrbitAngle = 0.0f;
		fourFaceOrbitRotation = glm::mat4(1.0f);
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		orbitTopAngle = 0.0f;
		orbitTopMat = glm::mat4(1.0f);
		drawing[0] = true;
		drawing[1] = false;
	}
	else if (key == GLFW_KEY_T)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceSelect = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		startRotateZ = !startRotateZ;
	}
	else if (key == GLFW_KEY_F)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceSelect = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		openFrontFace = !openFrontFace;
	}
	else if (key == GLFW_KEY_S)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceSelect = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		rotationSide = !rotationSide;
	}
	else if (key == GLFW_KEY_B)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceSelect = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		if (!scaleDown && !scaleUp) { scaleDown = true; }
		else if (!scaleUp && scaleDown)
		{
			scaleDown = false;
			scaleUp = true;
		}
		else if (!scaleDown && scaleUp)
		{
			scaleDown = true;
			scaleUp = false;
		}
	}
	else if (key == GLFW_KEY_1)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceOrbitSelect = false;
		activeOrbit = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		for (int i = 0; i < 4; ++i)
		{
			selectEdge[i] = false;
		}
		random_device rd;
		mt19937 gen(rd());
		uniform_int_distribution<int> edgeNumber(0, 3);
		int selectedEdgeIndex = edgeNumber(gen);
		selectEdge[selectedEdgeIndex] = true;
		twoFaceAngle = 0.0f;
		twoFaceRotation = glm::mat4(1.0f);
		twoFaceSelect = true;
		startTwoFaceRotate = true;
	}
	else if (key == GLFW_KEY_2)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		fourFaceSelect = false;
		startFourFaceOrbit = false;
		for (int i = 0; i < 4; ++i)
		{
			selectEdge[i] = false;
		}
		random_device rd;
		mt19937 gen(rd());
		uniform_int_distribution<int> edgeNumber(0, 3);
		int selectedEdgeIndex = edgeNumber(gen);
		selectEdge[selectedEdgeIndex] = true;
		orbitAngle = 0.0f;
		orbitMat = glm::mat4(1.0f);
		twoFaceSelect = true;
		twoFaceOrbitSelect = true;
		activeOrbit = true;
		startTwoFaceRotate = false;
	}
	else if (key == GLFW_KEY_4)
	{
		topBottomOrbitSelect = false;
		orbitTopandBottom = false;
		twoFaceOrbitSelect = false;
		activeOrbit = false;
		twoFaceSelect = false;
		startTwoFaceRotate = false;
		fourFaceOrbitAngle = 0.0f;
		fourFaceOrbitRotation = glm::mat4(1.0f);
		fourFaceSelect = true;
		startFourFaceOrbit = true;
	}
	else if (key == GLFW_KEY_5)
	{
		twoFaceOrbitSelect = false;
		activeOrbit = false;
		twoFaceSelect = false;
		startTwoFaceRotate = false;
		startFourFaceOrbit = false;
		orbitTopAngle = 0.0f;
		orbitTopMat = glm::mat4(1.0f);
		fourFaceSelect = true;
		topBottomOrbitSelect = true;
		orbitTopandBottom = true;
	}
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
	int side = width < height ? width : height; // 조건 ? 참일 때 값 : 거짓일 때 값.
	glViewport((width - side) / 2, (height - side) / 2, side, side);
}

void RotationYShape(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	glm::vec3 axis(0.f, 1.f, 0.f);
	rotation = glm::rotate(rotation, glm::radians(rotateAngle), axis);
}

void RotationTopZ(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	topRotation = glm::rotate(topRotation, glm::radians(rotateAngle), glm::vec3(0.f, 0.f, 1.f));
}

void OpenFront(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	if (frontFaceOpening)
	{
		frontFaceAngle += rotateAngle;
	}
	else
	{
		frontFaceAngle -= rotateAngle;
	}

	if (frontFaceAngle >= 90.0f)
	{
		frontFaceAngle = 90.0f;
		frontFaceOpening = false;
	}
	else if (frontFaceAngle <= 0.0f)
	{
		frontFaceAngle = 0.0f;
		frontFaceOpening = true;
	}

	openFaceRotation = glm::rotate(	glm::mat4(1.0f), glm::radians(-frontFaceAngle), glm::vec3(1.f, 0.f, 0.f));
}

void RotationSide(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	glm::vec3 axis = { 1.f, 0.f, 0.f };
	rotateSide = glm::rotate(rotateSide, glm::radians(rotateAngle), axis);
}

void ScaleSizeDown(float elapsedTime)
{
	float scaleSize = 0.1f * elapsedTime;
	originScale = originScale - scaleSize;
	if (originScale <= 0.f) { originScale = 0.f; }
	glm::vec3 factor = { originScale, originScale, 1.f};
	scaleMat = glm::scale(glm::mat4(1.f), factor);
}

void ScaleSizeUp(float elapsedTime)
{
	float scaleSize = 0.1f * elapsedTime;
	originScale = originScale + scaleSize;
	if (originScale >= 1.f) { originScale = 1.f; }
	glm::vec3 factor = { originScale, originScale, 1.f};
	scaleMat = glm::scale(glm::mat4(1.f), factor);
}

void TwoFaceRotate(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	twoFaceAngle += rotateAngle;
	if (twoFaceAngle >= 360.0f)
	{
		twoFaceAngle = 360.0f;
		startTwoFaceRotate = false;
	}
	glm::vec3 axis(0.f, 1.f, 0.f);
	twoFaceRotation = glm::rotate(glm::mat4(1.f), glm::radians(twoFaceAngle), axis);
}

void OrbitShape(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	orbitAngle += rotateAngle;
	if (orbitAngle >= 90.0f)
	{
		orbitAngle = 90.0f;
		activeOrbit = false;
	}
	glm::vec3 axis(0.f, 1.f, 0.f);
	orbitMat = glm::rotate(glm::mat4(1.f), glm::radians(orbitAngle), axis);
}

void OrbitFourFaces(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	fourFaceOrbitAngle += rotateAngle;
	glm::vec3 axis(0.f, 1.f, 0.f);
	fourFaceOrbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(fourFaceOrbitAngle), axis);
}

void OrbitTopBottom(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	orbitTopAngle += rotateAngle;
	glm::vec3 axis(1.f, 0.f, 0.f);
	orbitTopMat = glm::rotate(glm::mat4(1.f), glm::radians(orbitTopAngle), axis);
}
