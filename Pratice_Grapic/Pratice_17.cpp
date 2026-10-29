#include "general.h"
#include "readObj.h"
#include "read_file.h"

#include <cmath>
#include <cstddef>
#include <exception>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====

const int windowWidth = 1200;
const int windowHeight = 800;
const float rotationX = 30.0f;
const float rotationY = 30.0f;
const float rotateSpeed = 60.0f;
const char* vertexShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.frag";

struct Vertex
{
	glm::vec3 pos{};
	glm::vec3 color{};
};

struct ShapeVertexInfo
{
	GLint startVertex{}; // VBO에서 이 도형의 첫 정점 번호.
	GLsizei vertexCount{}; // 이 도형을 그릴 정점 개수.
};

vector<Vertex> vertices{};
vector<ObjVertex> cubeObjVertices{};
vector<ObjVertex> pyramidObjVertices{};
vector<ObjTexture> textures{};
vector<ObjNormal> normals{};
vector<ObjFace> faces{};
int faceNum{};
ShapeVertexInfo axisVertexInfo{}, cubeVertexInfo{}, pyramidVertexInfo{}, sphereVertexInfo{};
const glm::vec3 faceColors[6]{
	{ 0.f, 0.8f, 0.8f }, { 1.f, 0.2f, 0.2f }, { 0.2f, 0.4f, 1.f },
	{ 1.f, 0.3f, 0.8f }, { 0.3f, 0.8f, 0.2f }, { 1.f, 0.8f, 0.f }
};

int selectedShape = 3; // 1: 왼쪽, 2: 오른쪽, 3: 두 도형.
int shapeType[2]{ 0, 1 }; // 0: 구, 1: 육면체, 2: 사각뿔.
glm::vec3 shapePos[2]{};
glm::mat4 shapeRotation[2]{ glm::mat4(1.f), glm::mat4(1.f) };
float shapeScale[2]{ 1.f, 1.f };
bool tradeShape = false;
bool upperTrade = false;
bool scaleRotate = false;
float tradeTime = 0.f;
float scaleAngle = 0.f;
glm::vec3 tradeStartPos[2]{};
float savedScale[2]{ 1.f, 1.f };

glm::mat4 projection(1.f);
glm::mat4 rotation(1.f);
GLint transformLocation = -1;
glm::vec2 mousePos{};
GLuint shaderProgramID{}, vao{}, vbo{};

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
bool InitVertex();
void InitAxis();
bool InitObj(const string& path, vector<ObjVertex>& objVertices, ShapeVertexInfo& shapeVertexInfo);
void AddTriangle(const vector<ObjVertex>& objVertices,
	const ObjFacePoint& firstPoint, const ObjFacePoint& secondPoint,
	const ObjFacePoint& thirdPoint, const glm::vec3& color);
void InitSphere();
void InitVertexBuffer();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(const ShapeVertexInfo& shapeVertexInfo, const glm::mat4& transform, GLenum mode = GL_TRIANGLES);
void DrawScene();
void StartAnime(float elapsedTime);
void MoveShape(const glm::vec3& dist);
void RotationShape(float angle, const glm::vec3& axis);
void OrbitShape(float angle);
void ScaleShape(float factor, bool aroundOrigin);
void StartTrade(bool upperPath);
void TradingShape(float elapsedTime);
void ScaleRotateShape(float elapsedTime);
void ResetScene();
glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y);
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
		windowWidth, windowHeight, "Pratice_17", nullptr, nullptr);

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
	ResetScene();
	if (!InitVertex()) // CPU: OBJ 데이터를 읽고 정점의 위치를 만든다.
	{
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}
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
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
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

bool InitVertex()
{
	vertices.clear();
	InitAxis();
	if (!InitObj("model/test/cube.obj", cubeObjVertices, cubeVertexInfo)
		|| !InitObj("model/test/pyramid.obj", pyramidObjVertices, pyramidVertexInfo))
		return false;
	InitSphere();
	return true;
}

void InitAxis()
{
	axisVertexInfo.startVertex = static_cast<GLint>(vertices.size());
	const Vertex axisVertices[]{
		{ { -1.5f, 0.f, 0.f }, { 1.f, 0.4f, 0.4f } },
		{ {  1.5f, 0.f, 0.f }, { 1.f, 0.4f, 0.4f } },
		{ { 0.f, -1.5f, 0.f }, { 0.4f, 0.8f, 0.4f } },
		{ { 0.f,  1.5f, 0.f }, { 0.4f, 0.8f, 0.4f } },
		{ { 0.f, 0.f, -1.5f }, { 0.4f, 0.4f, 1.f } },
		{ { 0.f, 0.f,  1.5f }, { 0.4f, 0.4f, 1.f } }
	};
	for (const Vertex& vertex : axisVertices)
		vertices.push_back(vertex);
	axisVertexInfo.vertexCount = 6;
}

bool InitObj(const string& path, vector<ObjVertex>& objVertices, ShapeVertexInfo& shapeVertexInfo)
{
	string error;
	if (!Parsing_OBJ(path, objVertices, textures, normals, faces, faceNum, &error))
	{
		cerr << error << '\n';
		return false;
	}
	shapeVertexInfo.startVertex = static_cast<GLint>(vertices.size());
	for (int faceIndex = 0; faceIndex < faceNum; ++faceIndex)
	{
		const ObjFace& face = faces[faceIndex];
		const glm::vec3 color = faceColors[faceIndex % 6];
		// 첫 정점을 고정하고 삼각형 하나씩 추가한다.
		for (size_t i = 1; i + 1 < face.points.size(); ++i)
		{
			AddTriangle(objVertices,
				face.points[0], face.points[i], face.points[i + 1], color);
		}
	}
	shapeVertexInfo.vertexCount = static_cast<GLsizei>(vertices.size()) - shapeVertexInfo.startVertex;
	return true;
}

void AddTriangle(const vector<ObjVertex>& objVertices,
	const ObjFacePoint& firstPoint, const ObjFacePoint& secondPoint,
	const ObjFacePoint& thirdPoint, const glm::vec3& color)
{
	const ObjFacePoint trianglePoints[]{ firstPoint, secondPoint, thirdPoint };
	for (const ObjFacePoint& point : trianglePoints)
	{
		const ObjVertex& vertex = objVertices[point.vertex_idx];
		vertices.push_back({ { vertex.x, vertex.y, vertex.z }, color });
	}
}

void InitSphere()
{
	sphereVertexInfo.startVertex = static_cast<GLint>(vertices.size());
	for (int latitude = 0; latitude < 16; ++latitude)
	{
		float phi[2]{ glm::radians(latitude * 180.f / 16.f),
			glm::radians((latitude + 1) * 180.f / 16.f) };
		for (int longitude = 0; longitude < 32; ++longitude)
		{
			float theta[2]{ glm::radians(longitude * 360.f / 32.f),
				glm::radians((longitude + 1) * 360.f / 32.f) };
			glm::vec3 points[4]{};
			for (int i = 0; i < 4; ++i)
			{
				float p = phi[i / 2];
				float t = theta[i % 2];
				points[i] = { sin(p) * cos(t), cos(p), sin(p) * sin(t) };
			}
			const int indices[]{ 0, 2, 1, 1, 2, 3 };
			for (int i = 0; i < 6; ++i)
			{
				if ((latitude == 0 && i < 3) || (latitude == 15 && i >= 3))
					continue;
				glm::vec3 pos = points[indices[i]];
				glm::vec3 color = (pos + glm::vec3(1.f)) * 0.35f + glm::vec3(0.15f);
				vertices.push_back({ pos, color });
			}
		}
	}
	sphereVertexInfo.vertexCount = static_cast<GLsizei>(vertices.size()) - sphereVertexInfo.startVertex;
}

// ===== VAO / VBO =====

void InitVertexBuffer()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	SetupVertexArray(vao, vbo);
	UpdateVertexBuffer(vbo, vertices, GL_STATIC_DRAW);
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

// ===== 그리기 / 변환 =====

void DrawVertices(const ShapeVertexInfo& shapeVertexInfo, const glm::mat4& transform, GLenum mode)
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glBindVertexArray(vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glDrawArrays(mode, shapeVertexInfo.startVertex, shapeVertexInfo.vertexCount);
	glBindVertexArray(0);
}

void DrawScene()
{
	glClearColor(1.f, 1.f, 1.f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glm::mat4 sceneTransform = projection * rotation;
	DrawVertices(axisVertexInfo, sceneTransform, GL_LINES);

	for (int i = 0; i < 2; ++i)
	{
		glm::mat4 moveTransform = glm::translate(glm::mat4(1.f), shapePos[i]);
		glm::mat4 scaleTransform = glm::scale(glm::mat4(1.f), glm::vec3(0.23f * shapeScale[i]));
		// 오른쪽부터: 제자리 크기 -> 자전 -> 배치 -> 공통 좌표계 기울기.
		glm::mat4 shapeTransform = sceneTransform * moveTransform * shapeRotation[i] * scaleTransform;
		const ShapeVertexInfo& shapeVertexInfo = shapeType[i] == 0 ? sphereVertexInfo
			: (shapeType[i] == 1 ? cubeVertexInfo : pyramidVertexInfo);
		DrawVertices(shapeVertexInfo, shapeTransform);
	}
}

void MoveShape(const glm::vec3& dist)
{
	for (int i = 0; i < 2; ++i)
		if (selectedShape == 3 || selectedShape == i + 1)
			shapePos[i] += dist;
}

void RotationShape(float angle, const glm::vec3& axis)
{
	for (int i = 0; i < 2; ++i)
		if (selectedShape == 3 || selectedShape == i + 1)
			shapeRotation[i] = glm::rotate(shapeRotation[i], glm::radians(angle), axis);
}

void OrbitShape(float angle)
{
	glm::mat4 orbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	for (int i = 0; i < 2; ++i)
	{
		if (selectedShape == 3 || selectedShape == i + 1)
		{
			shapePos[i] = glm::vec3(orbitRotation * glm::vec4(shapePos[i], 1.f));
			shapeRotation[i] = orbitRotation * shapeRotation[i];
		}
	}
}

void ScaleShape(float factor, bool aroundOrigin)
{
	for (int i = 0; i < 2; ++i)
	{
		if (selectedShape == 3 || selectedShape == i + 1)
		{
			shapeScale[i] *= factor;
			if (scaleRotate)
				savedScale[i] *= factor;
			if (aroundOrigin)
				shapePos[i] *= factor;
		}
	}
}

// ===== 애니메이션 =====

void StartAnime(float elapsedTime)
{
	if (tradeShape) { TradingShape(elapsedTime); }
	if (scaleRotate) { ScaleRotateShape(elapsedTime); }
}

void StartTrade(bool upperPath)
{
	upperTrade = upperPath;
	tradeShape = true;
	scaleRotate = false;
	tradeTime = 0.f;
	for (int i = 0; i < 2; ++i)
		tradeStartPos[i] = shapePos[i];
}

void TradingShape(float elapsedTime)
{
	tradeTime = glm::min(tradeTime + elapsedTime / 2.f, 1.f);
	for (int i = 0; i < 2; ++i)
	{
		if (!upperTrade && tradeTime <= 0.5f)
			shapePos[i] = glm::mix(tradeStartPos[i], glm::vec3(0.f), tradeTime * 2.f);
		else if (!upperTrade)
			shapePos[i] = glm::mix(glm::vec3(0.f), tradeStartPos[1 - i], tradeTime * 2.f - 1.f);
		else
			shapePos[i] = glm::mix(tradeStartPos[i], tradeStartPos[1 - i], tradeTime);
		if (upperTrade)
			shapePos[i].y += (i == 0 ? 1.f : -1.f) * 0.6f * sin(glm::radians(180.f * tradeTime));
	}
	if (tradeTime >= 1.f)
	{
		shapePos[0] = tradeStartPos[1];
		shapePos[1] = tradeStartPos[0];
		tradeShape = false;
	}
}

void ScaleRotateShape(float elapsedTime)
{
	scaleAngle = fmod(scaleAngle + 90.f * elapsedTime, 360.f);
	float change = 0.4f * sin(glm::radians(scaleAngle));
	glm::mat4 orbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(rotateSpeed * elapsedTime), glm::vec3(0.f, 1.f, 0.f));
	for (int i = 0; i < 2; ++i)
	{
		shapeScale[i] = savedScale[i] * (1.f + (i == 0 ? change : -change));
		shapePos[i] = glm::vec3(orbitRotation * glm::vec4(shapePos[i], 1.f));
		shapeRotation[i] = glm::rotate(shapeRotation[i], glm::radians(rotateSpeed * elapsedTime), glm::vec3(1.f, 1.f, 0.f));
	}
}

void ResetScene()
{
	projection = glm::ortho(-1.5f, 1.5f, -1.5f, 1.5f, -5.f, 5.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1.f, 0.f, 0.f));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0.f, 1.f, 0.f));
	selectedShape = 3;
	tradeShape = false;
	upperTrade = false;
	scaleRotate = false;
	tradeTime = scaleAngle = 0.f;
	for (int i = 0; i < 2; ++i)
	{
		shapeType[i] = i;
		shapePos[i] = glm::vec3(i == 0 ? -0.7f : 0.7f, 0.f, 0.f);
		shapeRotation[i] = glm::mat4(1.f);
		shapeScale[i] = savedScale[i] = 1.f;
		tradeStartPos[i] = shapePos[i];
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

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT)
		return;
	bool reverse = (mods & GLFW_MOD_SHIFT) != 0;
	float direction = reverse ? -1.f : 1.f;

	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	else if (key == GLFW_KEY_X) { RotationShape(direction * 5.f, glm::vec3(1.f, 0.f, 0.f)); }
	else if (key == GLFW_KEY_Y) { RotationShape(direction * 5.f, glm::vec3(0.f, 1.f, 0.f)); }
	else if (key == GLFW_KEY_R) { OrbitShape(direction * 5.f); }
	else if (key == GLFW_KEY_A) { ScaleShape(reverse ? 1.f / 1.1f : 1.1f, false); }
	else if (key == GLFW_KEY_B) { ScaleShape(reverse ? 1.f / 1.1f : 1.1f, true); }
	else if (key == GLFW_KEY_D) { MoveShape(glm::vec3(-direction * 0.05f, 0.f, 0.f)); }
	else if (key == GLFW_KEY_E) { MoveShape(glm::vec3(0.f, direction * 0.05f, 0.f)); }
	else if (action == GLFW_PRESS)
	{
		if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3) { selectedShape = key - GLFW_KEY_1 + 1; }
		else if (key == GLFW_KEY_T) { StartTrade(false); }
		else if (key == GLFW_KEY_U) { StartTrade(true); }
		else if (key == GLFW_KEY_V)
		{
			tradeShape = false;
			scaleRotate = !scaleRotate;
			if (scaleRotate)
			{
				scaleAngle = 0.f;
				for (int i = 0; i < 2; ++i)
					savedScale[i] = shapeScale[i];
			}
		}
		else if (key == GLFW_KEY_C)
		{
			for (int i = 0; i < 2; ++i)
				shapeType[i] = (shapeType[i] + 1) % 3;
		}
		else if (key == GLFW_KEY_S) { ResetScene(); }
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
