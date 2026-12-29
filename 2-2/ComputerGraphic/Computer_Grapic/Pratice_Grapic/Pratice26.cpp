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
const char* vertexShaderPath = "GLSL_Pratice/Pratice_26/Pratice26.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_26/Pratice26.frag";
const glm::vec3 objectColor{ 0.f, 1.f, 0.f };

bool state[1]{ true };	// 0은 은면제거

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

// Pratice16의 사각뿔 애니메이션 상태.
bool openPyramid = false;
bool pyramidOpening = true;
bool openOnePyramid = false;
bool openOneFace = true;
bool repeatOneFace = true;
bool openSequence[5] = { true, false, false, false, false };
bool tradeFace = false;
bool rotateUpFace = false;
bool upFaceOpening = true;
int sequenceNum = 0;
int firstTradeFaceIndex = 0;
int secondTradeFaceIndex = 4;
float openAngle = 0.0f;
float oneFaceAngle = 0.f;
float tradeAngle = 0.f;
float xAngle = 0.f;
float zAngle = 0.f;

struct Vertex
{
	glm::vec3 pos{};   // 정점 하나의 위치: x, y, z
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
	glm::vec3 normal{};
};

struct FaceRange
{
	GLint first{};   // VBO에서 이 면의 첫 정점 위치.
	GLsizei count{}; // 이 면을 그리는 데 필요한 정점 개수.
};

struct Light
{
	glm::vec3 lightPos{0.f, 0.f, 1.2f}; // 공전 회전 전의 광원 위치
	glm::vec3 lightColor{1.f, 1.f, 1.f};

	bool enabled = true;

	float orbitAngle = 0.f; // 공전 각도(도)
	int orbitDirection = 0; // 0은 정지, +1/-1은 공전 방향

	float size = 0.05f;
};


vector<Vertex> rectVertices{}; // CPU에서 만드는 정점 목록.
vector<Vertex> axisVertices{};
vector<Vertex> pyramidVertices{};
FaceRange cubeFaces[6]{};
FaceRange pyramidFaces[5]{};
Light light;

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
glm::mat4 savedFaceTransforms[5]{
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f)
};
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
void OrbitLight(float elapsedTime);
void DrawScene();
void DrawRect();
void DrawPyramid();
void TransformPyramidFace(int faceIndex, glm::mat4& pyramidTransform);
bool GetPyramidFaceHinge(int faceIndex, glm::vec3& hingePosition, glm::vec3& rotationAxis);
void RotationOneFace(int faceIndex, glm::mat4& pyramidTransform);
void TradeTwoFace(int faceIdx, glm::mat4& pyramidTransform);
void RotationXFace(int faceIdx, glm::mat4& pyramidTransform);
void RotationZFace(int faceIdx, glm::mat4& pyramidTransform);
void OpenAllFace(float elapsedTime);
void OpenOneFace(float elapsedTime);
void TradingFace(float elapsedTime);
void RotateXFace(float elapsedTime);
void RotateZFace(float elapsedTime);
void ResetPyramidAnimation();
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
		windowWidth, windowHeight, "Pratice26", nullptr, nullptr);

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
		// 위(+Y)
		{ {  1,  1, -1 }, objectColor, { 0.f, 1.f, 0.f } },
		{ { -1,  1, -1 }, objectColor, { 0.f, 1.f, 0.f } },
		{ { -1,  1,  1 }, objectColor, { 0.f, 1.f, 0.f } },

		{ {  1,  1, -1 }, objectColor, { 0.f, 1.f, 0.f } },
		{ { -1,  1,  1 }, objectColor, { 0.f, 1.f, 0.f } },
		{ {  1,  1,  1 }, objectColor, { 0.f, 1.f, 0.f } },

		// 앞(+Z)
		{ {  1, -1,  1 }, objectColor, { 0.f, 0.f, 1.f } },
		{ {  1,  1,  1 }, objectColor, { 0.f, 0.f, 1.f } },
		{ { -1,  1,  1 }, objectColor, { 0.f, 0.f, 1.f } },

		{ {  1, -1,  1 }, objectColor, { 0.f, 0.f, 1.f } },
		{ { -1,  1,  1 }, objectColor, { 0.f, 0.f, 1.f } },
		{ { -1, -1,  1 }, objectColor, { 0.f, 0.f, 1.f } },

		// 왼쪽(-X)
		{ { -1, -1,  1 }, objectColor, { -1.f, 0.f, 0.f } },
		{ { -1,  1,  1 }, objectColor, { -1.f, 0.f, 0.f } },
		{ { -1,  1, -1 }, objectColor, { -1.f, 0.f, 0.f } },

		{ { -1, -1,  1 }, objectColor, { -1.f, 0.f, 0.f } },
		{ { -1,  1, -1 }, objectColor, { -1.f, 0.f, 0.f } },
		{ { -1, -1, -1 }, objectColor, { -1.f, 0.f, 0.f } },

		// 아래(-Y)
		{ { -1, -1, -1 }, objectColor, { 0.f, -1.f, 0.f } },
		{ {  1, -1, -1 }, objectColor, { 0.f, -1.f, 0.f } },
		{ {  1, -1,  1 }, objectColor, { 0.f, -1.f, 0.f } },

		{ { -1, -1, -1 }, objectColor, { 0.f, -1.f, 0.f } },
		{ {  1, -1,  1 }, objectColor, { 0.f, -1.f, 0.f } },
		{ { -1, -1,  1 }, objectColor, { 0.f, -1.f, 0.f } },

		// 오른쪽(+X)
		{ {  1, -1, -1 }, objectColor, { 1.f, 0.f, 0.f } },
		{ {  1,  1, -1 }, objectColor, { 1.f, 0.f, 0.f } },
		{ {  1,  1,  1 }, objectColor, { 1.f, 0.f, 0.f } },

		{ {  1, -1, -1 }, objectColor, { 1.f, 0.f, 0.f } },
		{ {  1,  1,  1 }, objectColor, { 1.f, 0.f, 0.f } },
		{ {  1, -1,  1 }, objectColor, { 1.f, 0.f, 0.f } },

		// 뒤(-Z)
		{ { -1, -1, -1 }, objectColor, { 0.f, 0.f, -1.f } },
		{ { -1,  1, -1 }, objectColor, { 0.f, 0.f, -1.f } },
		{ {  1,  1, -1 }, objectColor, { 0.f, 0.f, -1.f } },

		{ { -1, -1, -1 }, objectColor, { 0.f, 0.f, -1.f } },
		{ {  1,  1, -1 }, objectColor, { 0.f, 0.f, -1.f } },
		{ {  1, -1, -1 }, objectColor, { 0.f, 0.f, -1.f } }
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
		// 앞(+Z)
		{ {  1, -1,  1 }, objectColor },
		{ {  0,  1,  0 }, objectColor },
		{ { -1, -1,  1 }, objectColor },

		// 왼쪽(-X)
		{ { -1, -1,  1 }, objectColor },
		{ {  0,  1,  0 }, objectColor },
		{ { -1, -1, -1 }, objectColor },

		// 바닥(-Y)
		{ { -1, -1, -1 }, objectColor },
		{ {  1, -1, -1 }, objectColor },
		{ {  1, -1,  1 }, objectColor },

		{ { -1, -1, -1 }, objectColor },
		{ {  1, -1,  1 }, objectColor },
		{ { -1, -1,  1 }, objectColor },

		// 오른쪽(+X)
		{ {  1, -1, -1 }, objectColor },
		{ {  0,  1,  0 }, objectColor },
		{ {  1, -1,  1 }, objectColor },

		// 뒤(-Z)
		{ { -1, -1, -1 }, objectColor },
		{ {  0,  1,  0 }, objectColor },
		{ {  1, -1, -1 }, objectColor }
	};

	pyramidFaces[0] = { 0, 3 };
	pyramidFaces[1] = { 3, 3 };
	pyramidFaces[2] = { 6, 6 };
	pyramidFaces[3] = { 12, 3 };
	pyramidFaces[4] = { 15, 3 };

	for (const FaceRange& face : pyramidFaces)
	{
		const glm::vec3& origin = pyramidVertices[face.first].pos;
		const glm::vec3 edge1 = pyramidVertices[face.first + 1].pos - origin;
		const glm::vec3 edge2 = pyramidVertices[face.first + 2].pos - origin;
		const glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
		for (GLint i = face.first; i < face.first + face.count; ++i)
			pyramidVertices[i].normal = normal;
	}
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
	const GLint normalAttribute = glGetAttribLocation(shaderProgramID, "aNormal");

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

	glVertexAttribPointer(
		normalAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, normal)));
	glEnableVertexAttribArray(normalAttribute);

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
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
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

	int lightColorLocation = glGetUniformLocation(shaderProgramID, "lightColor");
	glUniform3f(lightColorLocation, light.lightColor.r, light.lightColor.g, light.lightColor.b);
	const glm::mat4 orbitTransform = glm::rotate(glm::mat4(1.f), glm::radians(light.orbitAngle),
		glm::vec3(0.f, 1.f, 0.f));
	const glm::vec3 worldLightPos = glm::vec3(axisRotation * orbitTransform * glm::vec4(light.lightPos, 1.f));
	glUniform3fv(glGetUniformLocation(shaderProgramID, "lightPos"), 1, glm::value_ptr(worldLightPos));
	const glm::mat4 inverseProjection = glm::inverse(projection);
	glUniformMatrix4fv(glGetUniformLocation(shaderProgramID, "inverseTransform"), 1, GL_FALSE,
		glm::value_ptr(inverseProjection));

	glm::mat4 axisTransform = projection * axisRotation;
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(axisTransform));
	DrawVertices(axisVao, static_cast<GLsizei>(axisVertices.size()), GL_LINES);

	if (drawing[0]) { DrawRect(); }
	else if (drawing[1]) { DrawPyramid(); }

	const glm::mat4 markerTransform = projection * glm::translate(glm::mat4(1.f), worldLightPos)
		* axisRotation * glm::scale(glm::mat4(1.f), glm::vec3(light.size));
	const GLint drawLightMarker = glGetUniformLocation(shaderProgramID, "drawLightMarker");
	glUniform1i(drawLightMarker, GL_TRUE);
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(markerTransform));
	DrawVertices(rectVao, static_cast<GLsizei>(rectVertices.size()));
	glUniform1i(drawLightMarker, GL_FALSE);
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
	glm::mat4 originalPyramidTransform = sceneTransform * scaleTransform;
	glBindVertexArray(pyramidVao);
	for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
	{
		glm::mat4 pyramidTransform = originalPyramidTransform * savedFaceTransforms[faceIndex];
		if (openPyramid)
		{
			TransformPyramidFace(faceIndex, pyramidTransform);
		}
		else if (openOnePyramid)
		{
			RotationOneFace(faceIndex, pyramidTransform);
		}
		else if (tradeFace)
		{
			if (faceIndex == firstTradeFaceIndex || faceIndex == secondTradeFaceIndex)
			{
				TradeTwoFace(faceIndex, pyramidTransform);
			}
		}
		else if (rotateUpFace)
		{
			if (faceIndex == 0 || faceIndex == 4)
			{
				RotationXFace(faceIndex, pyramidTransform);
			}
			else if (faceIndex == 1 || faceIndex == 3)
			{
				RotationZFace(faceIndex, pyramidTransform);
			}
		}
		glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(pyramidTransform));
		glDrawArrays(GL_TRIANGLES, pyramidFaces[faceIndex].first, pyramidFaces[faceIndex].count);
	}
	glBindVertexArray(0);
}

void TransformPyramidFace(int faceIndex, glm::mat4& pyramidTransform)
{
	glm::vec3 hingePosition(0.0f);
	glm::vec3 rotationAxis(0.0f);
	if (!GetPyramidFaceHinge(faceIndex, hingePosition, rotationAxis)) return;

	float faceAngle = (faceIndex == 3 || faceIndex == 4) ? -openAngle : openAngle;

	glm::mat4 moveToOriginTransform = glm::translate(glm::mat4(1.0f), -hingePosition);
	glm::mat4 faceRotation = glm::rotate(glm::mat4(1.0f), glm::radians(faceAngle), rotationAxis);
	glm::mat4 moveBackTransform = glm::translate(glm::mat4(1.0f), hingePosition);

	pyramidTransform = pyramidTransform * moveBackTransform * faceRotation * moveToOriginTransform;
}

void RotationOneFace(int faceIndex, glm::mat4& pyramidTransform)
{
	if (faceIndex < 0 || faceIndex >= 5 || faceIndex != sequenceNum || !openSequence[faceIndex]) return;

	glm::vec3 hingePosition(0.0f);
	glm::vec3 rotationAxis(0.0f);
	if (!GetPyramidFaceHinge(faceIndex, hingePosition, rotationAxis)) return;

	float faceAngle = (faceIndex == 3 || faceIndex == 4) ? -oneFaceAngle : oneFaceAngle;
	glm::mat4 moveToOriginTransform = glm::translate(glm::mat4(1.0f), -hingePosition);
	glm::mat4 faceRotation = glm::rotate(glm::mat4(1.0f), glm::radians(faceAngle), rotationAxis);
	glm::mat4 moveBackTransform = glm::translate(glm::mat4(1.0f), hingePosition);

	pyramidTransform = pyramidTransform * moveBackTransform * faceRotation * moveToOriginTransform;
	return;
}

void TradeTwoFace(int faceIdx, glm::mat4& pyramidTransform)
{
	glm::vec3 axis = { 0.f, 1.f, 0.f };
	float angle = tradeAngle;

	if (faceIdx == 0 || faceIdx == 1) { angle = -tradeAngle; }

	glm::mat4 rotationMat = glm::rotate(glm::mat4(1.f), glm::radians(angle), axis);

	pyramidTransform = pyramidTransform * rotationMat;
}

void RotationXFace(int faceIdx, glm::mat4& pyramidTransform)
{
	glm::vec3 axis = { 1.f, 0.f, 0.f };
	glm::vec3 hingePosition = { 0.f, -1.f, 0.f };
	float angle = xAngle;
	if (faceIdx == 0)
	{
		angle = -xAngle;
	}

	glm::mat4 moveToOriginTransform = glm::translate(glm::mat4(1.0f), hingePosition);
	glm::mat4 rotationMat = glm::rotate(glm::mat4(1.f), glm::radians(angle), axis);
	glm::mat4 moveBackTransform = glm::translate(glm::mat4(1.0f), -hingePosition);

	pyramidTransform = pyramidTransform * moveBackTransform * rotationMat * moveToOriginTransform;
}

void RotationZFace(int faceIdx, glm::mat4& pyramidTransform)
{
	glm::vec3 axis = { 0.f, 0.f, 1.f };
	glm::vec3 hingePosition = { 0.f, -1.f, 0.f };
	float angle = zAngle;
	if (faceIdx == 1)
	{
		angle = -zAngle;
	}

	glm::mat4 moveToOriginTransform = glm::translate(glm::mat4(1.0f), hingePosition);
	glm::mat4 rotationMat = glm::rotate(glm::mat4(1.f), glm::radians(angle), axis);
	glm::mat4 moveBackTransform = glm::translate(glm::mat4(1.0f), -hingePosition);

	pyramidTransform = pyramidTransform * moveBackTransform * rotationMat * moveToOriginTransform;
}

bool GetPyramidFaceHinge(int faceIndex, glm::vec3& hingePosition, glm::vec3& rotationAxis)
{
	if (faceIndex == 0)
	{
		hingePosition = glm::vec3(0.0f, -1.0f, 1.0f);
		rotationAxis = glm::vec3(1.0f, 0.0f, 0.0f);
	}
	else if (faceIndex == 1)
	{
		hingePosition = glm::vec3(-1.0f, -1.0f, 0.0f);
		rotationAxis = glm::vec3(0.0f, 0.0f, 1.0f);
	}
	else if (faceIndex == 3)
	{
		hingePosition = glm::vec3(1.0f, -1.0f, 0.0f);
		rotationAxis = glm::vec3(0.0f, 0.0f, 1.0f);
	}
	else if (faceIndex == 4)
	{
		hingePosition = glm::vec3(0.0f, -1.0f, -1.0f);
		rotationAxis = glm::vec3(1.0f, 0.0f, 0.0f);
	}
	else
	{
		return false;
	}

	return true;
}



// ===== 애니메이션: 시간에 따른 데이터 변경 =====

void StartAnime(float elapsedTime)
{
	if (startRotateY) { RotationYShape(elapsedTime); }
	if (light.orbitDirection != 0) { OrbitLight(elapsedTime); }
	// 선택한 도형의 애니메이션만 갱신한다. n으로 돌아오면 이어서 진행한다.
	if (drawing[1])
	{
		if (openPyramid) { OpenAllFace(elapsedTime); }
		else if (openOnePyramid) { OpenOneFace(elapsedTime); }
		else if (tradeFace) { TradingFace(elapsedTime); }
		else if (rotateUpFace)
		{
			RotateXFace(elapsedTime);
			RotateZFace(elapsedTime);
		}
		return;
	}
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

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	// 키를 처음 누른 순간만 처리한다. Q를 누르면 창을 닫는다.
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_Q)
		glfwSetWindowShouldClose(window, GLFW_TRUE);

	else if (key == GLFW_KEY_N)
	{
		// 사각형(기본)과 사각뿔을 한 번 누를 때마다 전환한다.
		drawing[0] = !drawing[0];
		drawing[1] = !drawing[0];
	}
	else if (key == GLFW_KEY_M)
	{
		// TODO: 조명 켜기/끄기
		if (light.enabled)
		{
			light.lightColor = glm::vec3(0.f);
		}
		else
		{
			light.lightColor = glm::vec3(1.f);
		}
		light.enabled = !light.enabled;
	}
	else if (key == GLFW_KEY_H) { state[0] = !state[0]; }
	else if (key == GLFW_KEY_Y)
	{
		startRotateY = !startRotateY;
	}
	else if (key == GLFW_KEY_R)
	{
		if ((mods & GLFW_MOD_SHIFT) == 0)
		{
			light.orbitDirection = light.orbitDirection == 0 ? 1 : -light.orbitDirection;
			return;
		}

		// Shift+R은 도형 애니메이션을 초기화한다.
		rotation = axisRotation;
		startRotateY = false;
		// S/T의 누적 회전 행렬과 실행 상태를 모두 초기화한다.
		startRotateZ = false;
		topRotation = glm::mat4(1.0f);
		rotationSide = false;
		rotateSide = glm::mat4(1.0f);
		scaleDown = false;
		scaleUp = false;
		originScale = 1.0f;
		scaleMat = glm::mat4(1.0f);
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
		ResetPyramidAnimation();
		for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
		{
			savedFaceTransforms[faceIndex] = glm::mat4(1.0f);
		}
		drawing[0] = true;
		drawing[1] = false;
	}
	else if (key == GLFW_KEY_Z)
	{
		if ((mods & GLFW_MOD_SHIFT) != 0)
		{
			// TODO: 조명을 객체에서 멀리 이동

			light.lightPos = { light.lightPos.x, light.lightPos.y, light.lightPos.z + 0.1f };

			if (light.lightPos.z >= 1.8f)
			{
				light.lightPos.z = 1.8f;
			}
		}
		else
		{
			// TODO: 조명을 객체에 가까이 이동
			light.lightPos = { light.lightPos.x, light.lightPos.y, light.lightPos.z - 0.1f };
			if (light.lightPos.z <= 0.5f)
			{
				light.lightPos.z = 0.5f;
			}
		}
	}
	else if (drawing[1])
	{
		// Pratice16의 6~9번 키는 사각뿔을 선택했을 때 사용한다.
		if (key == GLFW_KEY_6)
		{
			if (openPyramid)
			{
				pyramidOpening = !pyramidOpening;
			}
			else
			{
				ResetPyramidAnimation();
				openPyramid = true;
			}
		}
		if (key == GLFW_KEY_7)
		{
			if (openOnePyramid)
			{
				repeatOneFace = !repeatOneFace;
				openOneFace = repeatOneFace;
			}
			else
			{
				ResetPyramidAnimation();
				openOnePyramid = true;
			}
		}
		if (key == GLFW_KEY_8)
		{
			ResetPyramidAnimation();
			random_device randomDevice;
			mt19937 randomEngine(randomDevice());
			uniform_int_distribution<int> pairNumber(0, 1);
			int selectedPair = pairNumber(randomEngine);
			if (selectedPair == 0)
			{
				firstTradeFaceIndex = 0;
				secondTradeFaceIndex = 4;
			}
			else
			{
				firstTradeFaceIndex = 1;
				secondTradeFaceIndex = 3;
			}
			tradeFace = true;
		}
		if (key == GLFW_KEY_9)
		{
			if (rotateUpFace)
			{
				upFaceOpening = !upFaceOpening;
			}
			else
			{
				ResetPyramidAnimation();
				rotateUpFace = true;
			}
		}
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

void OrbitLight(float elapsedTime)
{
	light.orbitAngle += light.orbitDirection * rotationSpeed * elapsedTime;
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

	openFaceRotation = glm::rotate(glm::mat4(1.0f), glm::radians(-frontFaceAngle), glm::vec3(1.f, 0.f, 0.f));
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
	glm::vec3 factor = { originScale, originScale, 1.f };
	scaleMat = glm::scale(glm::mat4(1.f), factor);
}

void ScaleSizeUp(float elapsedTime)
{
	float scaleSize = 0.1f * elapsedTime;
	originScale = originScale + scaleSize;
	if (originScale >= 1.f) { originScale = 1.f; }
	glm::vec3 factor = { originScale, originScale, 1.f };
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

// ===== Pratice16: 사각뿔 애니메이션 =====

void ResetPyramidAnimation()
{
	openPyramid = false;
	openOnePyramid = false;
	tradeFace = false;
	rotateUpFace = false;
	openAngle = 0.0f;
	oneFaceAngle = 0.0f;
	tradeAngle = 0.0f;
	xAngle = 0.0f;
	zAngle = 0.0f;
	upFaceOpening = true;
	pyramidOpening = true;
	openOneFace = true;
	repeatOneFace = true;
	sequenceNum = 0;
	for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
	{
		openSequence[faceIndex] = (faceIndex == 0);
	}
}

void OpenAllFace(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	if (pyramidOpening)
	{
		openAngle += rotateAngle;
		if (openAngle >= 180.0f)
		{
			openAngle = 180.0f;
		}
	}
	else
	{
		openAngle -= rotateAngle;
		if (openAngle <= 0.0f)
		{
			openAngle = 0.0f;
		}
	}
}


void OpenOneFace(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	if (openOneFace)
	{
		oneFaceAngle += rotateAngle;
		if (oneFaceAngle >= 90.0f)
		{
			oneFaceAngle = 90.0f;
			openOneFace = false;
		}
	}
	else if (oneFaceAngle > 0.0f)
	{
		oneFaceAngle -= rotateAngle;
		if (oneFaceAngle <= 0.0f)
		{
			oneFaceAngle = 0.0f;
			openOneFace = repeatOneFace;
			openSequence[sequenceNum] = false;
			sequenceNum = (sequenceNum + 1) % 5;
			if (sequenceNum == 2) ++sequenceNum; // 바닥 면은 건너뛴다.
			openSequence[sequenceNum] = true;
		}
	}
}

void TradingFace(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	tradeAngle += rotateAngle;

	if (tradeAngle >= 180.f)
	{
		tradeAngle = 180.f;
		TradeTwoFace(firstTradeFaceIndex, savedFaceTransforms[firstTradeFaceIndex]);
		TradeTwoFace(secondTradeFaceIndex, savedFaceTransforms[secondTradeFaceIndex]);
		tradeAngle = 0.0f;
		tradeFace = false;
	}
}

void RotateXFace(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	if (upFaceOpening)
	{
		xAngle += rotateAngle;
		if (xAngle >= 90.f)
		{
			xAngle = 90.f;
		}
	}
	else
	{
		xAngle -= rotateAngle;
		if (xAngle <= 0.f)
		{
			xAngle = 0.f;
		}
	}
}

void RotateZFace(float elapsedTime)
{
	float rotateAngle = rotationSpeed * elapsedTime;
	if (upFaceOpening)
	{
		zAngle += rotateAngle;
		if (zAngle >= 90.f)
		{
			zAngle = 90.f;
		}
	}
	else
	{
		zAngle -= rotateAngle;
		if (zAngle <= 0.f)
		{
			zAngle = 0.f;
		}
	}
}
