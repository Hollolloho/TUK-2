#include "general.h"
#include "read_file.h"
#include "readObj.h"

#include <array>
#include <cstddef>
#include <exception>
#include <random>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====

const int windowWidth = 1200;
const int windowHeight = 800;
// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_28/Pratice28.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_28/Pratice28.frag";
const float offset = 0.05f;
const float floorHalf = 2.f;
const float tankHalfX = 1.07f; // 아래 몸체의 좌우 끝
const float tankHalfZ = 0.4f; // 아래 몸체의 앞뒤 끝

struct Vertex
{
	glm::vec3 pos{};   // 정점 하나의 위치: x, y.
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

struct Tank
{
	glm::vec3 position{ 0.f };

	float lowerHeight = 0.2f;
	float middleAngle = 0.f;
	float swapProgress = 0.f;
	float gunAngle = 0.f;
	float poleAngle = 0.f;
	bool lowerOn = false;
	bool lowerUp = true;
	bool middleOn = false;
	bool upperOn = false;
	bool upperFwd = true; // 상부 몸체의 위치 교환 진행 방향
	bool gunOn = false;
	bool gunFwd = true;   // 포신 각도가 증가하는 방향
	bool poleOn = false;
	bool poleFwd = true;  // 깃대 각도가 증가하는 방향

	glm::vec3 lowerBodyColor = { 0.9412f, 0.9020f, 0.5490f };
	glm::vec3 middleBodyColor = { 0.7412f, 0.7176f, 0.4196f };
	glm::vec3 highBodyColor = { 0.4196f, 0.5569f, 0.1373f };

	glm::vec3 gunColor{ 0.22f, 0.24f, 0.20f };
	glm::vec3 poleColor{ 0.55f, 0.35f, 0.16f };

	void Inittank();
	void UpdateAxis(const float& deltaTime);
	void LowerScaleY(float deltaTime);
	void MiddleRotateY(float deltaTime);
	void HighSwap(float deltaTime);
	void GunRotateY(float deltaTime);
	void PoleRotateX(float deltaTime);
	void draw(const glm::mat4& transform);
	void lowerDraw(const glm::mat4& transform);
	void middleDraw(const glm::mat4& transform);
	void highDraw(const glm::mat4& transform);
	void gunDraw(const glm::mat4& transform);
	void poleDraw(const glm::mat4& transform);
};

struct LightPalette
{
	const std::array<glm::vec3, 3> colors{ {
		{ 1.f, 1.f, 1.f },
		{ 1.f, 0.55f, 0.22f },
		{ 0.28f, 0.65f, 1.f },
	} };
	std::size_t index = 0;
};

struct Light
{
	// 조명 위치와 색
	LightPalette palette;
	glm::vec3 lightPos{ 1.8f, 1.5f, -1.8f };
	glm::vec3 lightColor = palette.colors.front();

	// 회전 각도 & 방향
	float orbitAngle = 0.f;
	int orbitDirection = 0;
	bool enabled = true;

	// 조명 행렬
	glm::mat4 model{ 1.f };

	void drawMarker();
};

vector<Vertex> vertices{}; // CPU에서 만드는 정점 목록.
vector<ObjVertex> objVtx{};
vector<ObjTexture> objTx{};
vector<ObjNormal> objNormal{};
vector<ObjFace> obj_face{};
Tank tank{};
Light light{};
int faceNum{};
glm::vec3 camPos(2.2f, 3.f, 8.f);
glm::vec3 camTarget(0.f, 0.2f, 0.f);
glm::vec3 camUp(0.f, 1.f, 0.f);
glm::vec3 floorColor(0.5f, 0.5f, 0.5f);
float camYaw = 0.f;
float orbitAngle = 0.f;
bool normalZ = false;
bool shiftZ = false;
bool normalX = false;
bool shiftX = false;
bool spinCW = false;
bool spinCCW = false;
bool orbitCW = false;
bool orbitCCW = false;

// 변환 행렬
glm::mat4 projection(1.0f);
glm::mat4 rotation(1.0f); // mat4(1.0f)는 좌표를 바꾸지 않는 4x4 단위 행렬이다.
glm::mat4 lowerMatrix(1.f);
glm::mat4 middleMatrix(1.f);
glm::mat4 leftHigh(1.f);
glm::mat4 rightHigh(1.f);
glm::mat4 leftGun(1.f);
glm::mat4 rightGun(1.f);
glm::mat4 leftPole(1.f);
glm::mat4 rightPole(1.f);


GLint modelLocation = -1;
GLint projectionLocation = -1;
GLint colorLocation = -1;
GLint lightPosLocation = -1;
GLint lightColorLocation = -1;
GLint lightMarkerLocation = -1;
GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint vao{};             // 정점을 어떻게 읽을지 기록하는 객체의 번호.
GLuint vbo{};             // GPU에 정점 데이터를 저장하는 버퍼의 번호.

// ===== 함수 선언 =====

bool LoadObj(const string& path);
void AddTriangle(const ObjFacePoint& firstPoint,
	const ObjFacePoint& secondPoint, const ObjFacePoint& thirdPoint);

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data,
	GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, const glm::mat4& model, const glm::vec3& color, GLenum mode = GL_TRIANGLES);
void StartAnime(float elapsedTime);
glm::vec3 RandomColor();
void ChangeColors();
void ResetScene();
void CameraUpdate(GLFWwindow* window, const float& deltaTime);
glm::mat4 CameraView(const glm::vec3& pos, const glm::vec3& target);
bool FloorFits(const glm::mat4& viewProjection);
float ClampCamMove(const glm::vec3& axis, float move);
void CameraMoveZ(GLFWwindow* window, const float& deltaTime);
void CameraMoveX(GLFWwindow* window, const float& deltaTime);
void CameraRotateY(const float& deltaTime);
void CameraOrbitY(const float& deltaTime);
void DrawFloor();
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
	glfwWindowHint(GLFW_SAMPLES, 4); // 경계의 계단 현상을 줄인다.

	GLFWwindow* window = glfwCreateWindow(
		windowWidth, windowHeight, "Practice 28", nullptr, nullptr);

	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	// 이 창에서 OpenGL 명령을 실행한다. 화면 갱신은 모니터 주기에 맞춘다.
	glfwSwapInterval(1);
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
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);

	int framebufferWidth{}, framebufferHeight{};
	// 실제 화면 버퍼의 픽셀 크기로 그릴 영역을 설정한다.
	glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
	framebufferSizeCallback(window, framebufferWidth, framebufferHeight);
	shaderProgramID = MakeShaderProgram();

	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	modelLocation = glGetUniformLocation(shaderProgramID, "model");
	projectionLocation = glGetUniformLocation(shaderProgramID, "projection");
	colorLocation = glGetUniformLocation(shaderProgramID, "objectColor");
	lightPosLocation = glGetUniformLocation(shaderProgramID, "lightPos");
	lightColorLocation = glGetUniformLocation(shaderProgramID, "lightColor");
	lightMarkerLocation = glGetUniformLocation(shaderProgramID, "isLightMarker");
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
		CameraUpdate(window, elapsedTime);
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

// ===== OBJ 파일 로드 ======

bool LoadObj(const string& path)
{
	string error;
	if (!Parsing_OBJ(path, objVtx, objTx, objNormal, obj_face, faceNum, &error))
	{
		cerr << error << endl;
		return false;
	}

	for (int faceIdx = 0; faceIdx < faceNum; ++faceIdx)
	{
		const ObjFace& face = obj_face[faceIdx];

		for (size_t i = 1; i + 1 < face.points.size(); ++i)
		{
			AddTriangle(face.points[0], face.points[i], face.points[i + 1]);
		}
	}
	return true;
}

void AddTriangle(const ObjFacePoint& firstPoint, const ObjFacePoint& secondPoint, const ObjFacePoint& thirdPoint)
{
	const ObjFacePoint trianglePoints[]{ firstPoint, secondPoint, thirdPoint };

	for (const ObjFacePoint& point : trianglePoints)
	{
		const ObjVertex& vertex = objVtx[point.vertex_idx];
		vertices.push_back({ { vertex.x, vertex.y, vertex.z }, tank.lowerBodyColor });
	}
}


// ===== 정점 생성: CPU 데이터 =====

void InitVertex()
{
	vertices.clear();
	if (!LoadObj("model/test/cube.obj")) return;
}

// ===== VAO / VBO: 생성 / 정점 형식 설정 / 데이터 업로드 =====

void InitVertexBuffer()
{
	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	SetupVertexArray(vao, vbo);
	UpdateVertexBuffer(vbo, vertices, GL_STATIC_DRAW);
}

void SetupVertexArray(GLuint targetVao, GLuint targetVbo)
{
	// 셰이더 입력 이름과 정점 구조의 각 멤버를 연결한다.
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");

	glBindVertexArray(targetVao);
	glBindBuffer(GL_ARRAY_BUFFER, targetVbo);

	// sizeof(Vertex): 정점 하나의 크기. offsetof: 해당 멤버의 시작 위치.
	glVertexAttribPointer(
		positionAttribute, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, pos)));
	glEnableVertexAttribArray(positionAttribute);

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

void DrawVertices(GLuint targetVao, GLsizei count, const glm::mat4& model, const glm::vec3& color, GLenum mode)
{
	// 삼각형: GL_TRIANGLES, 선분: GL_LINES, 닫힌 윤곽선: GL_LINE_LOOP.
	// 윤곽선 정점은 도형의 둘레 순서로 넣는다.
	glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(targetVao);
	glDrawArrays(mode, 0, count);
	glBindVertexArray(0);
}

void DrawFloor()
{
	glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, -0.05f, 0.f));
	model = glm::rotate(model, glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
	model = glm::scale(model, glm::vec3(floorHalf, 0.05f, floorHalf));

	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, floorColor, GL_TRIANGLES);
}

void Light::drawMarker() 
{
	const glm::vec3 markerColor(1.f, 0.f, 0.f);
	glUniform1i(lightMarkerLocation, GL_TRUE);
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, markerColor);
	glUniform1i(lightMarkerLocation, GL_FALSE);
}

void DrawScene()
{
	// 이전 프레임을 흰색으로 지운다.
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	glUseProgram(shaderProgramID); // 이후 그리기에 사용할 셰이더 프로그램 선택.

	// 실습에 맞는 도형 그리기 코드를 여기에 작성한다.
	// glm::lookat( 카메라 위치,  바라볼 지점, 위쪽 방향 )
	glm::mat4 view = CameraView(camPos, camTarget);

	const glm::mat4 viewProjection = projection * view;
	glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, glm::value_ptr(viewProjection));
	const glm::vec3 worldLightPos{ light.model[3] };
	glUniform3fv(lightPosLocation, 1, glm::value_ptr(worldLightPos));
	glUniform3fv(lightColorLocation, 1, glm::value_ptr(light.lightColor));

	DrawFloor();
	tank.draw(glm::mat4(1.f));
	light.drawMarker();
}

// ===== 애니메이션: 시간에 따른 데이터 변경 =====

void OrbitLight(float elapsedTime)
{
	// TODO: elapsedTime과 light.orbitDirection으로 light.orbitAngle을 갱신한다.
	// TODO: 정지 중에도 마지막 각도로 원점 기준 y축 회전을 light.model에 적용한다.
	const float rotationAngle = 60.f;

	light.orbitAngle += light.orbitDirection * rotationAngle * elapsedTime;
	const glm::mat4 orbit = glm::rotate(glm::mat4(1.f), glm::radians(light.orbitAngle), glm::vec3(0.f, 1.f, 0.f));
	light.model = orbit * light.model;
}

void StartAnime(float elapsedTime)
{
	tank.UpdateAxis(elapsedTime);
	const glm::mat4 lightTranslation = glm::translate(glm::mat4(1.f), light.lightPos);
	light.model = glm::scale(lightTranslation, glm::vec3(0.12f));
	OrbitLight(elapsedTime);
}

glm::vec3 RandomColor()
{
	static mt19937 gen(random_device{}());
	static uniform_real_distribution<float> color(0.15f, 0.85f);
	return glm::vec3(color(gen), color(gen), color(gen));
}

void ChangeColors()
{
	tank.lowerBodyColor = RandomColor();
	tank.middleBodyColor = RandomColor();
	tank.highBodyColor = RandomColor();
	tank.gunColor = RandomColor();
	tank.poleColor = RandomColor();
	floorColor = RandomColor();
}

void ResetScene()
{
	tank.Inittank();
	camPos = glm::vec3(2.2f, 3.f, 8.f);
	camTarget = glm::vec3(0.f, 0.2f, 0.f);
	camUp = glm::vec3(0.f, 1.f, 0.f);
	floorColor = glm::vec3(0.5f, 0.5f, 0.5f);
	camYaw = 0.f;
	orbitAngle = 0.f;
	normalZ = false;
	shiftZ = false;
	normalX = false;
	shiftX = false;
	spinCW = false;
	spinCCW = false;
	orbitCW = false;
	orbitCCW = false;
}

// ===== 콜백 =====

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	bool zDown = normalZ || shiftZ;
	bool xDown = normalX || shiftX;
	bool shift = (mods & GLFW_MOD_SHIFT) != 0;
	bool alt = (mods & GLFW_MOD_ALT) != 0;

	if (key == GLFW_KEY_Z)
	{
		zDown = action != GLFW_RELEASE;
	}
	if (key == GLFW_KEY_X)
	{
		xDown = action != GLFW_RELEASE;
	}

	normalZ = zDown && !shift;
	shiftZ = zDown && shift;
	normalX = xDown && !shift;
	shiftX = xDown && shift;

	if (action != GLFW_PRESS && action != GLFW_REPEAT)
		return;

	// 방향키는 누르고 있는 동안 반복 처리할 수 있다.
	switch (key)
	{

	//glm::clamp()는 값이 정해진 범위를 벗어나지 않게 묶어주는 함수 (현재값, 최솟값, 최댓값)
	case GLFW_KEY_LEFT:
		tank.position.x -= offset;
		tank.position.x = glm::clamp(tank.position.x, -floorHalf + tankHalfX, floorHalf - tankHalfX);
		return;
	case GLFW_KEY_RIGHT:
		tank.position.x += offset;
		tank.position.x = glm::clamp(tank.position.x, -floorHalf + tankHalfX, floorHalf - tankHalfX);
		return;
	case GLFW_KEY_UP:
		tank.position.z -= offset;
		tank.position.z = glm::clamp(tank.position.z, -floorHalf + tankHalfZ, floorHalf - tankHalfZ);
		return;
	case GLFW_KEY_DOWN:
		tank.position.z += offset;
		tank.position.z = glm::clamp(tank.position.z, -floorHalf + tankHalfZ, floorHalf - tankHalfZ);
		return;
	}

	// 나머지 명령은 키를 처음 눌렀을 때 한 번만 처리한다.
	if (action != GLFW_PRESS)
		return;

	switch (key)
	{
	case GLFW_KEY_Q:
	case GLFW_KEY_ESCAPE:
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		break;
	case GLFW_KEY_D: // Alt+D: 아래 몸체의 높이 확대/축소
		if (alt)
			tank.lowerOn = !tank.lowerOn;
		break;
	case GLFW_KEY_T: // 중앙 몸체의 y축 회전
		tank.middleOn = !tank.middleOn;
		break;
	case GLFW_KEY_L: // 상부 몸체 두 개의 위치 교환
		tank.upperOn = !tank.upperOn;
		break;
	case GLFW_KEY_G: // 포신을 서로 반대 방향으로 y축 회전
		tank.gunOn = !tank.gunOn;
		break;
	case GLFW_KEY_P: // 깃대를 서로 반대 방향으로 x축 회전
		tank.poleOn = !tank.poleOn;
		break;
	case GLFW_KEY_M:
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
		break;
	case GLFW_KEY_Y:
		if (!alt)
		{
			const int direction = shift ? -1 : 1;
			light.orbitDirection = light.orbitDirection == direction ? 0 : direction;
			break;
		}
		// Alt+y/Y: 기존 카메라 제자리 회전
		if (shift)
		{
			spinCCW = !spinCCW;
			spinCW = false;
		}
		else
		{
			spinCW = !spinCW;
			spinCCW = false;
		}
		break;
	case GLFW_KEY_R: // r/R: 화면 중심을 기준으로 카메라 공전 애니메이션/멈춤
		if (shift)
		{
			orbitCCW = !orbitCCW;
			orbitCW = false;
		}
		else
		{
			orbitCW = !orbitCW;
			orbitCCW = false;
		}
		break;
	case GLFW_KEY_O: // 객체 색상 변경
		ChangeColors();
		break;
	case GLFW_KEY_C:
		if (alt)
		{
			ResetScene(); // Alt+C: 기존 초기화
			break;
		}
		// TODO: c로 조명 색 세 가지 순환
		++light.palette.index;
		if (light.palette.index > 2)
		{
			light.palette.index = 0;
		}
		light.lightColor = glm::vec3(light.palette.colors[light.palette.index]);
		break;
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	// 창의 화면 버퍼 크기가 바뀌면 OpenGL이 그릴 영역도 바꾼다.
	if (width <= 0 || height <= 0)
	{
		return;
	}
	glViewport(0, 0, width, height);

	float aspect = static_cast<float>(width) / height;
	projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 40.f);
}

// ========== 카메라 회전 및 이동 ====================

void CameraUpdate(GLFWwindow* window, const float& deltaTime)
{
	CameraMoveZ(window, deltaTime);
	CameraMoveX(window, deltaTime);
	CameraRotateY(deltaTime);
	CameraOrbitY(deltaTime);
}

glm::mat4 CameraView(const glm::vec3& pos, const glm::vec3& target)
{
	glm::mat4 view = glm::lookAt(pos, target, camUp);

	// 카메라의 y축을 기준으로 회전하려면 view의 왼쪽에 곱한다.
	glm::mat4 spin = glm::rotate(glm::mat4(1.f), glm::radians(-camYaw), glm::vec3(0.f, 1.f, 0.f));
	return spin * view;
}

bool FloorFits(const glm::mat4& viewProjection)
{
	// 바닥 큐브의 여덟 모서리가 시야 안에 있는지 확인한다.
	for (int x = -1; x <= 1; x += 2)
	{
		for (int z = -1; z <= 1; z += 2)
		{
			for (int y = 0; y <= 1; ++y)
			{
				glm::vec4 point = viewProjection * glm::vec4(x * floorHalf, -0.1f * y, z * floorHalf, 1.f);

				if (point.w <= 0.f ||
					point.x < -point.w || point.x > point.w ||
					point.y < -point.w || point.y > point.w ||
					point.z < -point.w || point.z > point.w)
				{
					return false;
				}
			}
		}
	}

	return true;
}

float ClampCamMove(const glm::vec3& axis, float move)
{
	glm::mat4 view = CameraView(camPos, camTarget);
	if (!FloorFits(projection * view))
	{
		// 창 크기 변경으로 이미 잘린 경우에는 카메라를 다시 조정할 수 있다.
		return move;
	}

	glm::vec3 offset = axis * move;
	glm::mat4 nextView = CameraView(camPos + offset, camTarget + offset);
	if (!FloorFits(projection * nextView))
	{
		return 0.f;
	}
	return move;
}

void CameraMoveZ(GLFWwindow* window, const float& deltaTime)
{
	const bool positive = normalZ || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
	const bool negative = shiftZ || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
	if (positive == negative)
		return;

	const float speed = 1.f;
	const float step = speed * deltaTime;
	const float move = ClampCamMove(glm::vec3(0.f, 0.f, 1.f), positive ? step : -step);
	camPos.z += move;
	camTarget.z += move;
}

void CameraMoveX(GLFWwindow* window, const float& deltaTime)
{
	const bool alt = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS ||
		glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS;
	const bool positive = normalX || (!alt && glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS);
	const bool negative = shiftX || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
	if (positive == negative)
		return;

	const float speed = 1.f;
	const float step = speed * deltaTime;
	const float move = ClampCamMove(glm::vec3(1.f, 0.f, 0.f), positive ? step : -step);
	camPos.x += move;
	camTarget.x += move;
}

void CameraRotateY(const float& deltaTime)
{
	const float speed = 30.f;
	if (spinCW)
	{
		camYaw -= speed * deltaTime;
	}
	else if (spinCCW)
	{
		camYaw += speed * deltaTime;
	}

	if (camYaw >= 360.f)
	{
		camYaw -= 360.f;
	}
	else if (camYaw <= -360.f)
	{
		camYaw += 360.f;
	}
}

void CameraOrbitY(const float& deltaTime)
{
	const float speed = 30.f;
	float turn = 0.f;
	if (orbitCW)
	{
		turn = -speed * deltaTime;
	}
	else if (orbitCCW)
	{
		turn = speed * deltaTime;
	}
	else
	{
		return;
	}

	orbitAngle += turn;
	if (orbitAngle >= 360.f)
	{
		orbitAngle -= 360.f;
	}
	else if (orbitAngle <= -360.f)
	{
		orbitAngle += 360.f;
	}

	// 원점을 지나는 y축 주위로 카메라 위치와 바라보는 지점을 함께 이동한다.
	glm::mat4 orbit = glm::rotate(glm::mat4(1.f), glm::radians(turn), glm::vec3(0.f, 1.f, 0.f));
	camPos = glm::vec3(orbit * glm::vec4(camPos, 1.f));
	camTarget = glm::vec3(orbit * glm::vec4(camTarget, 1.f));
}

// --------- 변환 함수(탱크 회전/이동 등) ----------------

void Tank::LowerScaleY(float deltaTime)
{
	const float speed = 0.1f;
	if (lowerUp)
	{
		lowerHeight += speed * deltaTime;
	}
	else
	{
		lowerHeight -= speed * deltaTime;
	}

	if (lowerHeight >= 0.35f)
	{
		lowerHeight = 0.35f;
		lowerUp = false;
	}
	else if (lowerHeight <= 0.2f)
	{
		lowerHeight = 0.2f;
		lowerUp = true;
	}
}

void Tank::MiddleRotateY(float deltaTime)
{
	const float angle = 15.f;
	if (middleOn)
	{
		middleAngle += angle * deltaTime;
		if (middleAngle >= 360.f)
		{
			middleAngle = 0.f;
		}
	}
}

void Tank::HighSwap(float deltaTime)
{
	const float speed = 0.2f;

	if (upperFwd)
	{
		swapProgress += speed * deltaTime;
	}
	else
	{
		swapProgress -= speed * deltaTime;
	}

	if (swapProgress >= 1.f)
	{
		swapProgress = 1.f;
		upperFwd = false;
	}
	else if (swapProgress <= 0.f)
	{
		swapProgress = 0.f;
		upperFwd = true;
	}
}

void Tank::GunRotateY(float deltaTime)
{
	const float angle = 15.f;

	if (gunFwd)
	{
		gunAngle += angle * deltaTime;
		if (gunAngle >= 360.f)
		{
			gunAngle = 0.f;
		}
	}
}

void Tank::PoleRotateX(float deltaTime)
{
	// 깃대의 x축 회전 값을 갱신한다.
	const float angle = 15.f;

	if (poleFwd)
	{
		poleAngle += angle * deltaTime;
		if (poleAngle >= 360.f)
		{
			poleAngle = 0.f;
		}
	}
}

// --------- 구조체 함수 ----------

void Tank::Inittank()
{
	*this = Tank{};
}

void Tank::draw(const glm::mat4& transform)
{
	glm::mat4 tankTransform = glm::translate(transform, position);
	tank.lowerDraw(tankTransform);
	tank.middleDraw(tankTransform);
	tank.highDraw(tankTransform);
	tank.gunDraw(tankTransform);
	tank.poleDraw(tankTransform);
}

void Tank::UpdateAxis(const float& deltaTime)
{
	if (lowerOn)
	{
		LowerScaleY(deltaTime);
	}
	if (middleOn)
	{
		MiddleRotateY(deltaTime);
	}
	if (upperOn)
	{
		HighSwap(deltaTime);
	}
	if (gunOn)
	{
		GunRotateY(deltaTime);
	}
	if (poleOn)
	{
		PoleRotateX(deltaTime);
	}
}

void Tank::lowerDraw(const glm::mat4& transform)
{
	// 탱크 전체의 공통 변환
	lowerMatrix = transform;

	// 왼쪽 아래 몸체
	glm::mat4 model = glm::translate(lowerMatrix, glm::vec3(-0.57f, lowerHeight, 0.f));
	model = glm::scale(model, glm::vec3(0.5f, lowerHeight, 0.4f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, lowerBodyColor);

	// 오른쪽 아래 몸체: 공통 기준에서 다시 시작
	model = glm::translate(lowerMatrix, glm::vec3(0.57f, lowerHeight, 0.f));
	model = glm::scale(model, glm::vec3(0.5f, lowerHeight, 0.4f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, lowerBodyColor);
}

void Tank::middleDraw(const glm::mat4& transform)
{
	middleMatrix = glm::translate(lowerMatrix, glm::vec3(0.f, 2.f * lowerHeight + 0.08f, 0.f));
	middleMatrix = glm::rotate(middleMatrix, glm::radians(middleAngle), glm::vec3(0.f, 1.f, 0.f));
	glm::mat4 model = glm::scale(middleMatrix, glm::vec3(0.95f, 0.08f, 0.3f));

	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, middleBodyColor);
}

void Tank::highDraw(const glm::mat4& transform)
{
	//mix()는 시작 위치, 도착 위치, 진행도
	float leftX = glm::mix(-0.57f, 0.57f, swapProgress);
	float rightX = glm::mix(0.57f, -0.57f, swapProgress);
	leftHigh = glm::translate(middleMatrix, glm::vec3(leftX, 0.28f, 0.f));
	rightHigh = glm::translate(middleMatrix, glm::vec3(rightX, 0.28f, 0.f));

	glm::mat4 model = glm::scale(leftHigh, glm::vec3(0.4f, 0.2f, 0.4f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, highBodyColor);

	model = glm::scale(rightHigh, glm::vec3(0.4f, 0.2f, 0.4f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, highBodyColor);
}

void Tank::gunDraw(const glm::mat4& transform)
{
	leftGun = glm::translate(leftHigh, glm::vec3(0.f, 0.f, 0.4f));
	rightGun = glm::translate(rightHigh, glm::vec3(0.f, 0.f, 0.4f));

	glm::mat4 model = glm::rotate(leftGun, glm::radians(gunAngle), glm::vec3(0.f, 1.f, 0.f));
	model = glm::translate(model, glm::vec3(0.f, 0.f, 0.5f));
	model = glm::rotate(model, glm::radians(90.f), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.025f, 0.5f, 0.025f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, gunColor);


	model = glm::rotate(rightGun, glm::radians(360.f-gunAngle), glm::vec3(0.f, 1.f, 0.f));
	model = glm::translate(model, glm::vec3(0.f, 0.f, 0.5f));
	model = glm::rotate(model, glm::radians(90.f), glm::vec3(1.f, 0.f, 0.f));
	model = glm::scale(model, glm::vec3(0.025f, 0.5f, 0.025f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, gunColor);
}

void Tank::poleDraw(const glm::mat4& transform)
{
	leftPole = glm::translate(leftHigh, glm::vec3(0.f, 0.2f, 0.f));
	rightPole = glm::translate(rightHigh, glm::vec3(0.f, 0.2f, 0.f));

	glm::mat4 model = glm::rotate(leftPole, glm::radians(poleAngle), glm::vec3(1.f, 0.f, 0.f));
	model = glm::translate(model, glm::vec3(0.f, 0.5f, 0.f));
	model = glm::scale(model, glm::vec3 (0.025f, 0.5f, 0.025f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, poleColor);

	model = glm::rotate(rightPole, glm::radians(-poleAngle), glm::vec3(1.f, 0.f, 0.f));
	model = glm::translate(model, glm::vec3(0.f, 0.5f, 0.f));
	model = glm::scale(model, glm::vec3(0.025f, 0.5f, 0.025f));
	DrawVertices(vao, static_cast<GLsizei>(vertices.size()), model, poleColor);
}
