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
const float rotationX = 30.0f;
const float rotationY = 30.0f;
const float rotateSpeed = 60.0f;
// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.frag";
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
	glm::vec3 pos{};   // 정점 하나의 위치: x, y, z.
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

const glm::vec3 pyramidFaceColors[5]{
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 1.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 1.0f, 1.0f, 0.0f }
};

struct FaceRange
{
	GLint first{};   // VBO에서 이 면의 첫 정점 위치.
	GLsizei count{}; // 이 면을 그리는 데 필요한 정점 개수.
};

vector<Vertex> axisVertices{};
vector<Vertex> pyramidVertices{};
FaceRange pyramidFaces[5]{};
// 변환 행렬
glm::mat4 projection(1.0f);
glm::mat4 rotation(1.0f); // mat4(1.0f)는 좌표를 바꾸지 않는 4x4 단위 행렬이다.
glm::mat4 axisRotation(1.0f);
glm::mat4 originalPyramidTransform(1.0f);
glm::mat4 savedFaceTransforms[5]{
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f),
	glm::mat4(1.0f)
};
GLint transformLocation = -1;	// 행렬을 어느 변수에 전달할지 알려줌 (uniform에 알려줌)

//마우스 좌표
glm::vec2 mousePos{};

GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint axisVao{};
GLuint axisVbo{};
GLuint pyramidVao{};
GLuint pyramidVbo{};

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void InitAxis();
void InitPyramid();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data,
	GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode = GL_TRIANGLES);
glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y);
void DrawPyramid();
void TransformPyramidFace(int faceIndex, glm::mat4& pyramidTransform);
bool GetPyramidFaceHinge(int faceIndex, glm::vec3& hingePosition, glm::vec3& rotationAxis);
void RotationOneFace(int faceIndex, glm::mat4& pyramidTransform);
void TradeTwoFace(int faceIdx, glm::mat4& pyramidTransform);
void RotationXFace(int faceIdx, glm::mat4& pyramidTransform);
void RotationZFace(int faceIdx, glm::mat4& pyramidTransform);
void DrawScene();
void StartAnime(float elapsedTime);
void OpenAllFace(float elapsedTime);
void OpenOneFace(float elapsedTime);
void TradingFace(float elapsedTime);
void RotateXFace(float elapsedTime);
void RotateZFace(float elapsedTime);
void ResetPyramidAnimation();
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
		windowWidth, windowHeight, "Pratice_16", nullptr, nullptr);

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
	framebufferSizeCallback(window, framebufferWidth, framebufferHeight);
	glEnable(GL_DEPTH_TEST);
	shaderProgramID = MakeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	axisRotation = rotation;
	glm::mat4 scaleTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.35f));
	originalPyramidTransform = projection * rotation * scaleTransform;

	InitVertex();       // CPU: 정점의 위치와 색을 만든다.
	InitVertexBuffer(); // GPU: VAO/VBO를 만들고 정점을 업로드한다.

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
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);

	glm::mat4 axisTransform = projection * axisRotation;
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(axisTransform));
	DrawVertices(axisVao, static_cast<GLsizei>(axisVertices.size()), GL_LINES);

	DrawPyramid();
}

void DrawPyramid()
{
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
	if (openPyramid) { OpenAllFace(elapsedTime); }
	else if (openOnePyramid) { OpenOneFace(elapsedTime); }
	else if (tradeFace) { TradingFace(elapsedTime); }
	else if (rotateUpFace)
	{
		RotateXFace(elapsedTime);
		RotateZFace(elapsedTime);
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

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
	// 키를 처음 누른 순간만 처리한다. Q 또는 ESC를 누르면 창을 닫는다.
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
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
	float rotateAngle = rotateSpeed * elapsedTime;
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
	float rotateAngle = rotateSpeed * elapsedTime;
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
	float rotateAngle = rotateSpeed * elapsedTime;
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
	float rotateAngle = rotateSpeed * elapsedTime;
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
	float rotateAngle = rotateSpeed * elapsedTime;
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
