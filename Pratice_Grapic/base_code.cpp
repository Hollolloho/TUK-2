#include "general.h"
#include "read_file.h"
#include "readObj.h"

#include <exception>
#include <string>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// ===== 실습에 맞게 변경할 설정 =====

const int windowWidth = 1200;
const int windowHeight = 800;
const char* vertexShaderPath = "GLSL_Pratice/Base/Base.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Base/Base.frag";
const char* cubePath = "model/test/cube.obj";

// OBJ 하나를 읽어 여러 객체에서 공유한다.
struct Mesh
{
	GLuint vao{};
	GLuint vbo{};
	GLsizei count{};

	bool LoadObj(const string& path);
	void Draw(const glm::mat4& transform, const glm::vec3& color) const;
	void Clear();
};

// 실습의 객체에 맞게 변수와 함수를 추가하거나 구조체를 새로 만든다.
struct Object
{
	glm::vec3 position{ 0.f, 0.5f, 0.f };
	glm::vec3 size{ 0.5f, 0.5f, 0.5f };
	glm::vec3 color{ 0.9f, 0.45f, 0.15f };
	float angle = 0.f;

	glm::mat4 GetTransform(const glm::mat4& scene) const;
	void Update(float deltaTime);
	void Draw(const glm::mat4& scene, const Mesh& mesh) const;
};

Mesh cube;
Object object;

glm::vec3 camPos(4.f, 4.f, 8.f);
glm::vec3 camTarget(0.f, 0.f, 0.f);
glm::vec3 camUp(0.f, 1.f, 0.f);
glm::mat4 projection(1.f);
float aspect = 1.f;
bool perspective = true;
glm::vec2 mousePos(0.f);

GLuint shaderProgramID{};
GLint positionLocation = -1;
GLint transformLocation = -1;
GLint colorLocation = -1;

// ===== 함수 선언 =====

void UpdateProjection();
glm::mat4 SceneTransform();
glm::mat4 FloorTransform(const glm::mat4& scene);
void CameraOrbit(float angle);
void ResetScene();
void DrawFloor(const glm::mat4& scene);
void DrawScene();
void StartAnime(float deltaTime);
void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
GLuint MakeShaderProgram();
GLuint CompileShader(GLenum shaderType, const string& path);

// ===== 창 생성과 메인 루프 =====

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
	glfwWindowHint(GLFW_SAMPLES, 4);

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Base Code", nullptr, nullptr);
	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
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
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);

	int width{}, height{};
	glfwGetFramebufferSize(window, &width, &height);
	framebufferSizeCallback(window, width, height);

	shaderProgramID = MakeShaderProgram();
	if (shaderProgramID == 0)
	{
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}
	positionLocation = glGetAttribLocation(shaderProgramID, "aPosition");
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	colorLocation = glGetUniformLocation(shaderProgramID, "uColor");
	if (positionLocation == -1 || transformLocation == -1 || colorLocation == -1)
	{
		cerr << "Shader inputs or uniforms not found\n";
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	// 다른 OBJ가 필요하면 Mesh를 추가하고 같은 방법으로 LoadObj를 호출한다.
	if (!cube.LoadObj(cubePath))
	{
		glDeleteProgram(shaderProgramID);
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		double currentTime = glfwGetTime();
		float deltaTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(deltaTime);
		DrawScene();
		glfwSwapBuffers(window);
	}

	// 추가로 불러온 Mesh도 창을 닫기 전에 Clear한다.
	cube.Clear();
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

// ===== OBJ 읽기 =====

bool Mesh::LoadObj(const string& path)
{
	vector<ObjVertex> positions;
	vector<ObjTexture> textures;
	vector<ObjNormal> normals;
	vector<ObjFace> faces;
	int faceCount{};
	string error;
	if (!Parsing_OBJ(path, positions, textures, normals, faces, faceCount, &error))
	{
		cerr << error << '\n';
		return false;
	}

	vector<glm::vec3> vertices;
	for (const ObjFace& face : faces)
	{
		// 다각형 면을 삼각형으로 나눈다. 볼록한 면에 사용하는 방식이다.
		for (size_t i = 1; i + 1 < face.points.size(); ++i)
		{
			const ObjFacePoint points[] = { face.points[0], face.points[i], face.points[i + 1] };
			for (const ObjFacePoint& point : points)
			{
				const ObjVertex& vertex = positions[point.vertex_idx];
				vertices.push_back(glm::vec3(vertex.x, vertex.y, vertex.z));
			}
		}
	}
	if (vertices.empty())
	{
		cerr << "No faces in OBJ: " << path << '\n';
		return false;
	}

	Clear();
	count = static_cast<GLsizei>(vertices.size());
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(static_cast<GLuint>(positionLocation), 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
	glEnableVertexAttribArray(static_cast<GLuint>(positionLocation));
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	return true;
}

void Mesh::Clear()
{
	if (vbo != 0)
	{
		glDeleteBuffers(1, &vbo);
	}
	if (vao != 0)
	{
		glDeleteVertexArrays(1, &vao);
	}
	vao = 0;
	vbo = 0;
	count = 0;
}

// ===== 변환행렬 =====

glm::mat4 Object::GetTransform(const glm::mat4& scene) const
{
	glm::mat4 model = glm::translate(scene, position);
	model = glm::rotate(model, glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	model = glm::scale(model, size);
	return model;
}

glm::mat4 FloorTransform(const glm::mat4& scene)
{
	// cube.obj의 각 축 범위는 -1 ~ 1이다.
	glm::mat4 model = glm::translate(scene, glm::vec3(0.f, -0.05f, 0.f));
	model = glm::scale(model, glm::vec3(4.f, 0.05f, 4.f));
	return model;
}

glm::mat4 SceneTransform()
{
	glm::mat4 view = glm::lookAt(camPos, camTarget, camUp);
	return projection * view;
}

void UpdateProjection()
{
	if (perspective)
	{
		projection = glm::perspective(glm::radians(45.f), aspect, 0.1f, 100.f);
	}
	else
	{
		projection = glm::ortho(-5.f * aspect, 5.f * aspect, -5.f, 5.f, 0.1f, 100.f);
	}
}

void CameraOrbit(float angle)
{
	glm::mat4 turn = glm::rotate(glm::mat4(1.f), glm::radians(angle), glm::vec3(0.f, 1.f, 0.f));
	camPos = camTarget + glm::vec3(turn * glm::vec4(camPos - camTarget, 0.f));
}

// ===== 업데이트 =====

void Object::Update(float deltaTime)
{
	// 예: angle += 30.f * deltaTime;  // 초당 30도 회전
	(void)deltaTime;
}

void StartAnime(float deltaTime)
{
	object.Update(deltaTime);
	// 다른 객체의 Update도 여기에 호출한다.
}

// ===== 그리기 =====

void Mesh::Draw(const glm::mat4& transform, const glm::vec3& color) const
{
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glUniform3fv(colorLocation, 1, glm::value_ptr(color));
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, count);
	glBindVertexArray(0);
}

void Object::Draw(const glm::mat4& scene, const Mesh& mesh) const
{
	glm::mat4 model = GetTransform(scene);
	mesh.Draw(model, color);
}

void DrawFloor(const glm::mat4& scene)
{
	glm::mat4 model = FloorTransform(scene);
	cube.Draw(model, glm::vec3(0.45f, 0.48f, 0.45f));
}

void DrawScene()
{
	glClearColor(0.75f, 0.85f, 0.95f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);

	glm::mat4 scene = SceneTransform();
	DrawFloor(scene);
	object.Draw(scene, cube);
	// 다른 객체의 Draw도 여기에 호출한다.
}

// ===== 초기화와 입력 =====

void ResetScene()
{
	object = Object{};
	camPos = glm::vec3(4.f, 4.f, 8.f);
	camTarget = glm::vec3(0.f, 0.f, 0.f);
	camUp = glm::vec3(0.f, 1.f, 0.f);
	perspective = true;
	UpdateProjection();
}

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT)
	{
		return;
	}
	if (key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE)
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
	else if (key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT)
	{
		float angle = 3.f;
		if (key == GLFW_KEY_RIGHT)
		{
			angle = -angle;
		}
		CameraOrbit(angle);
	}
	else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD ||
		key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
	{
		glm::vec3 direction = camPos - camTarget;
		float distance = glm::length(direction);
		float step = 0.5f;
		if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
		{
			step = -step;
		}
		distance = glm::clamp(distance + step, 2.f, 30.f);
		camPos = camTarget + glm::normalize(direction) * distance;
	}
	else if (key == GLFW_KEY_P && action == GLFW_PRESS)
	{
		// p: 원근 투영, Shift+P: 직각 투영
		perspective = (mods & GLFW_MOD_SHIFT) == 0;
		UpdateProjection();
	}
	else if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		ResetScene();
	}
	// 실습에 필요한 키 입력을 여기에 추가한다.
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		return;
	}
	glViewport(0, 0, width, height);
	aspect = static_cast<float>(width) / height;
	UpdateProjection();
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
	if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
	{
		return;
	}

	double x{}, y{};
	int width{}, height{};
	glfwGetCursorPos(window, &x, &y);
	glfwGetWindowSize(window, &width, &height);
	if (width <= 0 || height <= 0)
	{
		return;
	}
	// 화면상의 -1 ~ 1 좌표이다. 3D 공간 좌표와는 다르다.
	mousePos.x = static_cast<float>(2.0 * x / width - 1.0);
	mousePos.y = static_cast<float>(1.0 - 2.0 * y / height);
}

// ===== 셰이더 읽기와 연결 =====

GLuint CompileShader(GLenum shaderType, const string& path)
{
	string source;
	try
	{
		source = filetobuf(path);
	}
	catch (const exception& error)
	{
		cerr << error.what() << '\n';
		return 0;
	}
	const char* text = source.c_str();
	GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &text, nullptr);
	glCompileShader(shader);

	GLint success{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		GLchar log[512]{};
		glGetShaderInfoLog(shader, 512, nullptr, log);
		cerr << "Shader compilation failed: " << path << '\n' << log << '\n';
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

GLuint MakeShaderProgram()
{
	GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexShaderPath);
	GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath);
	if (vertex == 0 || fragment == 0)
	{
		glDeleteShader(vertex);
		glDeleteShader(fragment);
		return 0;
	}

	GLuint program = glCreateProgram();
	glAttachShader(program, vertex);
	glAttachShader(program, fragment);
	glLinkProgram(program);
	glDeleteShader(vertex);
	glDeleteShader(fragment);

	GLint success{};
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		GLchar log[512]{};
		glGetProgramInfoLog(program, 512, nullptr, log);
		cerr << "Shader program link failed\n" << log << '\n';
		glDeleteProgram(program);
		return 0;
	}
	return program;
}
