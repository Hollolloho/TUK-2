#include "general.h"
#include "readObj.h"
#include "read_file.h"

#include <cstddef>
#include <exception>
#include <vector>

using namespace std;

// ===== 기본 설정 / 정점 구조 / 전역 데이터 =====

const int windowWidth = 1200;
const int windowHeight = 800;
// 새 셰이더를 사용할 때는 아래 두 경로를 바꾼다. 실행 작업 폴더 기준 경로이다.
const char* vertexShaderPath = "GLSL_Pratice/Pratice_8/Pratice_8.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_8/Pratice_8.frag";

struct Vertex
{
	glm::vec3 pos{};   // 정점 하나의 위치: x, y, z.
	glm::vec3 color{}; // 정점 하나의 색: r, g, b. 각 값은 0 ~ 1.
};

struct FaceRange
{
	GLint first{};   // VBO에서 이 면의 첫 정점 위치.
	GLsizei count{}; // 이 면을 그리는 데 필요한 정점 개수.
};

vector<Vertex> vertices{}; // CPU에서 만드는 정점 목록.
// OBJ에서 읽은 원본 데이터. 저장 공간은 이 실습 파일이 소유한다.
vector<ObjVertex> objOneVertices{};
vector<ObjVertex> objTwoVertices{};
vector<ObjTexture> textures{};
vector<ObjNormal> normals{};
vector<ObjFace> faces{};
int faceNum{}; // OBJ의 f 행 개수. 사각형도 하나의 면으로 센다.
vector<FaceRange> shapeOne{};
vector<FaceRange> shapeTwo{};
// 변환 행렬
glm::mat4 projection(1.0f);
glm::mat4 rotation(1.0f); // mat4(1.0f)는 좌표를 바꾸지 않는 4x4 단위 행렬이다.
GLuint transformLocation = -1;	// 행렬을 어느 변수에 전달할지 알려줌 (uniform에 알려줌)

//마우스 좌표
glm::vec2 mousePos{};

GLuint shaderProgramID{}; // 연결된 셰이더 프로그램의 번호.
GLuint vao{};             // 정점을 어떻게 읽을지 기록하는 객체의 번호.
GLuint vbo{};             // GPU에 정점 데이터를 저장하는 버퍼의 번호.

// ===== 함수 선언 =====

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
bool InitVertex();
void SetupVertexArray(GLuint targetVao, GLuint targetVbo);
void UpdateVertexBuffer(GLuint targetVbo, const vector<Vertex>& data,
	GLenum usage = GL_DYNAMIC_DRAW);
void DrawVertices(GLuint targetVao, GLsizei count, GLenum mode = GL_TRIANGLES);
glm::vec2 ConvertMouse(GLFWwindow* window, double x, double y);
void StartAnime(float elapsedTime);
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
	string error;
	if (!Parsing_OBJ("model/test/cube.obj", objOneVertices, textures, normals, faces, faceNum, &error))
	{
		cerr << error << '\n';
		return false;
	}
	vertices.clear();
	for (const ObjVertex& vertex : objOneVertices)
	{
		vertices.push_back({ { vertex.x, vertex.y, vertex.z }, { 1.f, 1.f, 1.f } });
	}
	return true;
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
	// 실습에 맞는 도형 그리기 코드를 여기에 작성한다.
}

// ===== 애니메이션: 시간에 따른 데이터 변경 =====

void StartAnime(float elapsedTime)
{
	// 애니메이션을 추가할 자리. elapsedTime은 이전 프레임부터 지난 시간(초)이다.
	// 예: 위치 변화량 = 초당 속도 * elapsedTime.
	// vertices를 수정했다면 UpdateVertexBuffer(vbo, vertices)를 호출한다.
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
	// 추가 키 입력 처리는 여기에 작성한다.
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
