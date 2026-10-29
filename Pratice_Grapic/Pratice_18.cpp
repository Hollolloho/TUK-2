#include "general.h"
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
const char* vertexShaderPath = "GLSL_Pratice/Pratice_13/Pratice_13.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_18/Pratice_18.frag";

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
ShapeVertexInfo sphereVertexInfo{}, circleVertexInfo{};
const float orbitRadius[3]{ 1.65f, 2.05f, 2.45f };
const float orbitSpeed[3]{ 25.f, 37.f, 50.f };
const float orbitTilt[3]{ 0.f, 45.f, -45.f };
const float planetSize[3]{ 0.2f, 0.17f, 0.22f };
const float moonRadius[3]{ 0.36f, 0.4f, 0.42f };
const float moonSpeed[3]{ 100.f, 140.f, 180.f };
const glm::vec3 planetColor[3]{
	{ 0.1f, 0.75f, 0.3f }, { 1.f, 0.45f, 0.1f }, { 0.65f, 0.2f, 0.85f }
};
const glm::vec3 moonColor[3]{
	{ 0.95f, 0.15f, 0.2f }, { 0.1f, 0.75f, 0.9f }, { 0.95f, 0.8f, 0.15f }
};
float orbitAngle[3]{ 15.f, 145.f, 265.f };
float moonAngle[3]{ 0.f, 120.f, 240.f };
float orbitScale = 1.f;
float centerScale = 1.f;
float centerAngle = 0.f;
float moonTiltAngle = 0.f;
bool perspectiveProjection = false;
bool wireModel = false;
bool changeOrbitRadius = false;
bool orbitGrowing = false;
bool scaleCenter = false;
bool rotateMoonOrbit = false;
glm::vec3 centerColor(0.15f, 0.3f, 1.f);
glm::vec3 scenePos{};
glm::mat4 projection(1.f);
glm::mat4 rotation(1.f);
GLint transformLocation = -1;
GLint colorLocation = -1;
glm::vec2 mousePos{};
GLuint shaderProgramID{}, vao{}, vbo{};

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
bool InitVertex();
void InitSphere();
void InitCircle();
void InitVertexBuffer();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data, GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(const ShapeVertexInfo& shapeVertexInfo, const glm::mat4& transform, const glm::vec3& color, GLenum mode = GL_TRIANGLES);
glm::mat4 GetOrbitTransform(int index);
glm::vec3 GetPlanetPosition(int index);
glm::mat4 GetMoonTransform(int index);
void DrawScene();
void StartAnime(float elapsedTime);
void ChangeOrbitRadius(float elapsedTime);
void ScaleCenter(float elapsedTime);
void SetProjection();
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
		windowWidth, windowHeight, "Pratice_18", nullptr, nullptr);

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
	colorLocation = glGetUniformLocation(shaderProgramID, "uColor");
	ResetScene();
	if (!InitVertex()) // CPU: 구와 궤도의 정점 위치를 만든다.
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
	InitSphere();
	InitCircle();
	return true;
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
				glm::vec3 color(0.7f + 0.3f * pos.y); // 위쪽을 밝게 해 구의 곡면을 구분한다.
				vertices.push_back({ pos, color });
			}
		}
	}
	sphereVertexInfo.vertexCount = static_cast<GLsizei>(vertices.size()) - sphereVertexInfo.startVertex;
}

void InitCircle()
{
	circleVertexInfo.startVertex = static_cast<GLint>(vertices.size());
	// xy 평면의 반지름 1인 원. 행성 궤도는 이 원을 xz 평면으로 돌려 사용한다.
	for (int i = 0; i < 120; ++i)
	{
		float angle = glm::radians(i * 360.f / 120.f);
		vertices.push_back({ { cos(angle), sin(angle), 0.f }, { 1.f, 1.f, 1.f } });
	}
	circleVertexInfo.vertexCount = static_cast<GLsizei>(vertices.size()) - circleVertexInfo.startVertex;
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

// ===== 그리기 / 행성 및 달의 변환 =====

void DrawVertices(const ShapeVertexInfo& shapeVertexInfo, const glm::mat4& transform, const glm::vec3& color, GLenum mode)
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(vao);
	glDrawArrays(mode, shapeVertexInfo.startVertex, shapeVertexInfo.vertexCount);
	glBindVertexArray(0);
}

glm::mat4 GetOrbitTransform(int index)
{
	// xz 평면을 z축 기준으로 각각 0, +45, -45도 기울인다.
	return glm::rotate(glm::mat4(1.f), glm::radians(orbitTilt[index]), glm::vec3(0.f, 0.f, 1.f));
}

glm::vec3 GetPlanetPosition(int index)
{
	glm::mat4 orbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(orbitAngle[index]), glm::vec3(0.f, 1.f, 0.f));
	glm::vec4 pos(orbitRadius[index] * orbitScale, 0.f, 0.f, 1.f);
	return glm::vec3(GetOrbitTransform(index) * orbitRotation * pos);
}

glm::mat4 GetMoonTransform(int index)
{
	glm::mat4 moveTransform = glm::translate(glm::mat4(1.f), GetPlanetPosition(index));
	glm::mat4 orbitRotation = glm::rotate(glm::mat4(1.f), glm::radians(moonTiltAngle), glm::vec3(0.f, 0.f, 1.f));
	// 처음에는 공통 기울기를 상쇄해 달의 궤도가 화면과 평행하게 보이게 한다.
	// 3번을 누르면 행성 중심의 z축에 대한 회전을 그 앞에 적용한다.
	return moveTransform * orbitRotation * glm::inverse(rotation);
}

void DrawScene()
{
	glClearColor(0.91f, 0.95f, 0.87f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glPolygonMode(GL_FRONT_AND_BACK, wireModel ? GL_LINE : GL_FILL);

	glm::mat4 view = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, -8.f)) * rotation;
	glm::mat4 sceneTransform = projection * view * glm::translate(glm::mat4(1.f), scenePos);
	glm::mat4 centerTransform = sceneTransform * glm::scale(glm::mat4(1.f), glm::vec3(0.38f * centerScale));
	DrawVertices(sphereVertexInfo, centerTransform, centerColor);

	for (int i = 0; i < 3; ++i)
	{
		float radius = orbitRadius[i] * orbitScale;
		glm::mat4 orbitTransform = sceneTransform * GetOrbitTransform(i);
		orbitTransform = glm::rotate(orbitTransform, glm::radians(90.f), glm::vec3(1.f, 0.f, 0.f));
		orbitTransform = glm::scale(orbitTransform, glm::vec3(radius));
		DrawVertices(circleVertexInfo, orbitTransform, glm::vec3(0.4f), GL_LINE_LOOP);

		glm::mat4 planetTransform = sceneTransform * glm::translate(glm::mat4(1.f), GetPlanetPosition(i));
		planetTransform = glm::scale(planetTransform, glm::vec3(planetSize[i]));
		DrawVertices(sphereVertexInfo, planetTransform, planetColor[i]);

		glm::mat4 moonTransform = sceneTransform * GetMoonTransform(i);
		float moonDistance = moonRadius[i] * orbitScale;
		glm::mat4 moonOrbitTransform = glm::scale(moonTransform, glm::vec3(moonDistance));
		DrawVertices(circleVertexInfo, moonOrbitTransform, glm::vec3(0.5f), GL_LINE_LOOP);

		moonTransform = glm::rotate(moonTransform, glm::radians(moonAngle[i]), glm::vec3(0.f, 0.f, 1.f));
		moonTransform = glm::translate(moonTransform, glm::vec3(moonDistance, 0.f, 0.f));
		moonTransform = glm::scale(moonTransform, glm::vec3(0.07f));
		DrawVertices(sphereVertexInfo, moonTransform, moonColor[i]);
	}
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

// ===== 애니메이션 =====

void StartAnime(float elapsedTime)
{
	for (int i = 0; i < 3; ++i)
	{
		orbitAngle[i] = fmod(orbitAngle[i] + orbitSpeed[i] * elapsedTime, 360.f);
		moonAngle[i] = fmod(moonAngle[i] + moonSpeed[i] * elapsedTime, 360.f);
	}
	if (changeOrbitRadius) { ChangeOrbitRadius(elapsedTime); }
	if (scaleCenter) { ScaleCenter(elapsedTime); }
	if (rotateMoonOrbit)
		moonTiltAngle = fmod(moonTiltAngle + 45.f * elapsedTime, 360.f);
}

void ChangeOrbitRadius(float elapsedTime)
{
	orbitScale += (orbitGrowing ? 1.f : -1.f) * 0.3f * elapsedTime;
	if (orbitScale >= 1.3f || orbitScale <= 0.7f)
	{
		orbitScale = glm::clamp(orbitScale, 0.7f, 1.3f);
		changeOrbitRadius = false;
	}
}

void ScaleCenter(float elapsedTime)
{
	centerAngle = fmod(centerAngle + 90.f * elapsedTime, 360.f);
	float angle = glm::radians(centerAngle);
	centerScale = 1.f + 0.25f * sin(angle);
	centerColor = glm::vec3(0.5f + 0.35f * sin(angle),
		0.5f + 0.35f * sin(angle + glm::radians(120.f)),
		0.5f + 0.35f * sin(angle + glm::radians(240.f)));
}

void SetProjection()
{
	if (perspectiveProjection)
		projection = glm::perspective(glm::radians(45.f), 1.f, 0.1f, 40.f);
	else
		projection = glm::ortho(-3.8f, 3.8f, -3.8f, 3.8f, 0.1f, 40.f);
}

void ResetScene()
{
	perspectiveProjection = false;
	wireModel = false;
	changeOrbitRadius = false;
	orbitGrowing = false;
	scaleCenter = false;
	rotateMoonOrbit = false;
	orbitScale = centerScale = 1.f;
	centerAngle = moonTiltAngle = 0.f;
	centerColor = glm::vec3(0.15f, 0.3f, 1.f);
	scenePos = glm::vec3(0.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(30.f), glm::vec3(1.f, 0.f, 0.f));
	for (int i = 0; i < 3; ++i)
	{
		orbitAngle[i] = 15.f + 130.f * i;
		moonAngle[i] = 120.f * i;
	}
	SetProjection();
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

	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	// PDF에 적힌 순서: w/a/s/d = 좌/우/상/하. 카메라 대신 객체 전체를 이동한다.
	else if (key == GLFW_KEY_W) { scenePos.x -= 0.1f; }
	else if (key == GLFW_KEY_A) { scenePos.x += 0.1f; }
	else if (key == GLFW_KEY_S) { scenePos.y += 0.1f; }
	else if (key == GLFW_KEY_D) { scenePos.y -= 0.1f; }
	else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) { scenePos.z += 0.1f; }
	else if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) { scenePos.z -= 0.1f; }
	else if (key == GLFW_KEY_P)
	{
		perspectiveProjection = reverse;
		SetProjection();
	}
	else if (key == GLFW_KEY_M) { wireModel = reverse; }
	else if (action == GLFW_PRESS)
	{
		if (key == GLFW_KEY_1)
		{
			orbitGrowing = !orbitGrowing;
			changeOrbitRadius = true;
		}
		else if (key == GLFW_KEY_2) { scaleCenter = !scaleCenter; }
		else if (key == GLFW_KEY_3) { rotateMoonOrbit = !rotateMoonOrbit; }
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
