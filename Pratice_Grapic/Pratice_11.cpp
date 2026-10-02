#include "general.h"
#include "read_file.h"

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const float shapeWidth = 0.05f;
const float shapeHeight = 0.05f;

GLuint shaderProgramID{};
GLuint shapeVao{};
GLuint shapeVbo{};
GLuint lineVao{};
GLuint lineVbo{};
GLint selectedUniformLocation{ -1 };

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void InitVertexBuffer();
void InitVertex();
void DrawScene();
GLuint MakeShaderProgram();
GLuint CompileShader();

struct Vertex
{
	glm::vec2 pos{};
	glm::vec2 color{};
};

struct Shape
{
	vector<Vertex> vtx;

};

int main()
{
	if (!glfwInit())
	{
		cerr << "GLFW initialization failed\n";
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(
		windowWidth, windowHeight, "Practice 8", nullptr, nullptr);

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

	while (!glfwWindowShouldClose(window))
	{
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteBuffers(1, &shapeVbo);
	glDeleteVertexArrays(1, &shapeVao);
	glDeleteBuffers(1, &lineVbo);
	glDeleteVertexArrays(1, &lineVao);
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
		GL_FRAGMENT_SHADER, "GLSL_Pratice/Pratice_8/Pratice_8.frag");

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
	// 링크된 셰이더 프로그램에서 각 입력 변수의 번호를 조회한다.
	const GLint positionAttribute = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint colorAttribute = glGetAttribLocation(shaderProgramID, "aColor");

	// VAO는 정점 입력 설정을, VBO는 실제 좌표와 색 데이터를 저장한다.
	glGenVertexArrays(1, &shapeVao);
	glGenBuffers(1, &shapeVbo);

	glBindVertexArray(shapeVao);
	glBindBuffer(GL_ARRAY_BUFFER, shapeVbo);
	// 정점 3개를 담을 공간만 확보한다. 실제 데이터는 나중에 넣는다.
	glBufferData(GL_ARRAY_BUFFER, 3 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

	// 정점 하나: [x, y, r, g, b]. 위치는 맨 앞의 float 2개이다.
	// stride는 다음 정점의 같은 속성까지 이동할 거리
	glVertexAttribPointer(
		positionAttribute, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(positionAttribute);

	// 색은 x, y 뒤의 float 3개이며 다음 정점까지의 간격은 동일하다.
	glVertexAttribPointer(
		colorAttribute, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
		(void*)(2 * sizeof(float)));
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
	glBindVertexArray(shapeVao);
	glBindBuffer(GL_ARRAY_BUFFER, shapeVbo);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void InitVertex()
{

}