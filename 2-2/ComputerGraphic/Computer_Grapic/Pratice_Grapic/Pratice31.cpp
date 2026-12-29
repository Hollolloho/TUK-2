#include "general.h"
#include "read_file.h"

#include <cstddef>
#include <exception>
#include <initializer_list>
#include <vector>
#include <cmath>
#include <glm/gtc/noise.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

const int windowWidth = 800;
const int windowHeight = 700;
const int textureCount = 6;
const char* vertexShaderPath = "GLSL_Pratice/Pratice_31/Pratice31.vert";
const char* fragmentShaderPath = "GLSL_Pratice/Pratice_31/Pratice31.frag";

struct Vertex
{
	glm::vec3 pos;
	glm::vec2 uv; // U는 이미지의 가로 좌표, V는 세로 좌표다.
};

struct Face
{
	GLint first;
	GLsizei count;
};

vector<Vertex> vertices;
vector<Face> cubeFaces, pyramidFaces;
Face backgroundFace{};
GLuint vao{}, vbo{}, shaderProgramID{};
GLuint faceTextures[textureCount]{};
GLuint backgroundTexture{};
GLint transformLocation{};
GLint alphaLocation{};
glm::mat4 projection(1.f);
const glm::mat4 view = glm::lookAt(glm::vec3(0.f, 0.f, 7.f), glm::vec3(0.f), glm::vec3(0.f, 1.f, 0.f));

bool drawCube = true;
float angleX = 23.f, angleY = -32.f;
int rotateX = 0, rotateY = 0;
bool blendOn = false;
float objectAlpha = 0.55f;

void keyCallback(GLFWwindow* window, int key, int scanCode, int action, int mods);
void framebufferSizeCallback(GLFWwindow* window, int width, int height);
GLuint MakeShaderProgram();
void InitVertex();
void InitVertexBuffer();
void InitTextures();
GLuint MakeBackgroundTexture();
void StartAnime(float elapsedTime);
void DrawScene();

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
	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Practice 31", nullptr, nullptr);
	if (!window)
	{
		cerr << "Window creation failed\n";
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW initialization failed\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glfwSetKeyCallback(window, keyCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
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

	glUseProgram(shaderProgramID);
	transformLocation = glGetUniformLocation(shaderProgramID, "transform");
	alphaLocation = glGetUniformLocation(shaderProgramID, "alpha");
	// sampler2D에 텍스처 객체 번호 대신 텍스처 유닛 번호(0)를 전달한다.
	glUniform1i(glGetUniformLocation(shaderProgramID, "imageTexture"), 0);
	glActiveTexture(GL_TEXTURE0);

	InitVertex();
	InitVertexBuffer();
	InitTextures();
	backgroundTexture = MakeBackgroundTexture();

	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		const double currentTime = glfwGetTime();
		const float elapsedTime = static_cast<float>(currentTime - previousTime);
		previousTime = currentTime;

		StartAnime(elapsedTime);
		DrawScene();
		glfwSwapBuffers(window);
	}

	glDeleteTextures(textureCount, faceTextures);
	glDeleteTextures(1, &backgroundTexture);
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

// ===== 셰이더 파일 읽기 / 컴파일 / 연결 =====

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
	const GLuint shader = glCreateShader(shaderType);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint success{};
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		GLchar errorLog[512]{};
		glGetShaderInfoLog(shader, sizeof(errorLog), nullptr, errorLog);
		cerr << "Shader compilation failed: " << filePath << '\n' << errorLog << '\n';
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

GLuint MakeShaderProgram()
{
	const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexShaderPath);
	const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderPath);
	if (vertexShader == 0 || fragmentShader == 0)
	{
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		return 0;
	}

	const GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);
	glLinkProgram(program);
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	GLint success{};
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (!success)
	{
		GLchar errorLog[512]{};
		glGetProgramInfoLog(program, sizeof(errorLog), nullptr, errorLog);
		cerr << "Shader program link failed\n" << errorLog << '\n';
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

// ===== 정점 위치와 UV =====

Face AddFace(initializer_list<glm::vec3> corners)
{
	const glm::vec2 quadUV[]{ { 0.f, 0.f }, { 1.f, 0.f }, { 1.f, 1.f }, { 0.f, 1.f } };
	const glm::vec2 triangleUV[]{ { 0.f, 0.f }, { 1.f, 0.f }, { 0.5f, 1.f } };
	const bool triangle = corners.size() == 3;
	const glm::vec2* uv = triangle ? triangleUV : quadUV;
	const int indices[]{ 0, 1, 2, 0, 2, 3 };
	const Face face{ static_cast<GLint>(vertices.size()), triangle ? 3 : 6 };

	// 같은 3D 모서리도 면마다 UV가 달라질 수 있으므로 면별 정점을 따로 저장한다.
	for (int i = 0; i < face.count; ++i)
	{
		const int index = indices[i];
		vertices.push_back({ corners.begin()[index], uv[index] });
	}
	return face;
}

void InitVertex()
{
	// 밖에서 볼 때 왼쪽 아래부터 반시계 방향으로 각 면의 정점을 넣는다.
	const glm::vec3 a(-1.f, -1.f, 1.f), b(1.f, -1.f, 1.f);
	const glm::vec3 c(1.f, -1.f, -1.f), d(-1.f, -1.f, -1.f);
	const glm::vec3 e(-1.f, 1.f, 1.f), f(1.f, 1.f, 1.f);
	const glm::vec3 g(1.f, 1.f, -1.f), h(-1.f, 1.f, -1.f);
	const glm::vec3 top(0.f, 1.f, 0.f);

	cubeFaces = {
		AddFace({ a, b, f, e }), // 앞
		AddFace({ b, c, g, f }), // 오른쪽
		AddFace({ c, d, h, g }), // 뒤
		AddFace({ d, a, e, h }), // 왼쪽
		AddFace({ e, f, g, h }), // 위
		AddFace({ d, c, b, a }), // 아래
	};
	pyramidFaces = {
		AddFace({ a, b, top }),
		AddFace({ b, c, top }),
		AddFace({ c, d, top }),
		AddFace({ d, a, top }),
		AddFace({ d, c, b, a }),
	};

	// 변환 행렬을 단위 행렬로 주면 이 사각형은 화면 전체를 덮는다.
	backgroundFace = AddFace({ { -1.f, -1.f, 0.f }, { 1.f, -1.f, 0.f },
		{ 1.f, 1.f, 0.f }, { -1.f, 1.f, 0.f } });
}

void InitVertexBuffer()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

	const GLint position = glGetAttribLocation(shaderProgramID, "aPosition");
	const GLint texCoord = glGetAttribLocation(shaderProgramID, "aTexCoord");
	glVertexAttribPointer(position, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, pos)));
	glEnableVertexAttribArray(position);
	glVertexAttribPointer(texCoord, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
		reinterpret_cast<void*>(offsetof(Vertex, uv)));
	glEnableVertexAttribArray(texCoord);
	glBindVertexArray(0);
}

// ===== 이미지 픽셀 생성 / 텍스처 업로드 =====

GLuint UploadTexture(int width, int height, const unsigned char* pixels)
{
	GLuint texture{};
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // RGB 픽셀 3바이트를 줄마다 빈칸 없이 읽는다.
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glGenerateMipmap(GL_TEXTURE_2D);
	return texture;
}

void InitTextures()
{
	const int imageSize = 64;
	const int glyphScale = 4;
	const int glyphLeft = 22;
	const int glyphBottom = 14;
	const unsigned char colors[textureCount][3]{
		{ 255, 211, 61 }, { 71, 200, 133 }, { 102, 193, 243 },
		{ 248, 151, 185 }, { 177, 151, 236 }, { 248, 164, 111 }
	};
	const char* glyphs[textureCount][7]{
		{ ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" }, // A
		{ "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####." }, // B
		{ ".####", "#....", "#....", "#....", "#....", "#....", ".####" }, // C
		{ "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." }, // D
		{ "#####", "#....", "#....", "####.", "#....", "#....", "#####" }, // E
		{ "#####", "#....", "#....", "####.", "#....", "#....", "#...." }, // F
	};
	vector<unsigned char> pixels(imageSize * imageSize * 3);

	for (int face = 0; face < textureCount; ++face)
	{
		for (int y = 0; y < imageSize; ++y)
		{
			for (int x = 0; x < imageSize; ++x)
			{
				const int gx = x - glyphLeft;
				const int gy = y - glyphBottom;
				// 이미지의 y는 아래에서 시작하고, 글자 배열은 위에서 시작한다.
				const bool ink = gx >= 0 && gx < 5 * glyphScale && gy >= 0 && gy < 7 * glyphScale
					&& glyphs[face][6 - gy / glyphScale][gx / glyphScale] == '#';
				const size_t offset = (y * imageSize + x) * 3;
				for (int channel = 0; channel < 3; ++channel)
					pixels[offset + channel] = ink ? 36 : colors[face][channel];
			}
		}
		faceTextures[face] = UploadTexture(imageSize, imageSize, pixels.data());
	}
}

// 배경도 도형의 면처럼 RGB 픽셀을 만들어 한 장의 텍스처로 올린다.
GLuint MakeBackgroundTexture()
{
	const int width = 768;
	const int height = 512;
	vector<unsigned char> pixels(width * height * 3);
	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			const glm::vec2 uv(static_cast<float>(x) / (width - 1), static_cast<float>(y) / (height - 1));
			const glm::vec2 point(uv.x * 1.5f, uv.y);
			const glm::vec3 sky = glm::mix(glm::vec3(0.50f, 0.77f, 0.96f),
				glm::vec3(0.07f, 0.28f, 0.62f), uv.y);

			// 서로 다른 크기의 노이즈를 더해 구름의 큰 덩어리와 작은 가장자리를 만든다.
			float cloud = 0.5f;
			float scale = 5.f;
			float weight = 0.50f;
			for (int layer = 0; layer < 5; ++layer)
			{
				cloud += weight * glm::perlin(point * scale + glm::vec2(7.3f, 2.1f));
				scale *= 2.f;
				weight *= 0.5f;
			}
			cloud += 0.08f * (1.f - uv.y);
			const float coverage = glm::smoothstep(0.53f, 0.68f, cloud);
			const glm::vec3 cloudColor = glm::mix(glm::vec3(0.75f, 0.81f, 0.90f),
				glm::vec3(1.f, 0.99f, 0.96f), glm::smoothstep(0.60f, 0.80f, cloud));

			const float sunDistance = glm::distance(point, glm::vec2(0.36f, 0.76f));
			const float sunlight = 0.65f * exp(-13.f * sunDistance)
				+ 0.85f * (1.f - glm::smoothstep(0.013f, 0.022f, sunDistance));
			const glm::vec3 sunlitSky = glm::mix(sky, glm::vec3(1.f, 0.98f, 0.84f), glm::min(sunlight, 1.f));

			const glm::vec3 color = glm::mix(sunlitSky, cloudColor, coverage) * 255.f;
			const size_t offset = (y * width + x) * 3;
			pixels[offset] = static_cast<unsigned char>(color.r);
			pixels[offset + 1] = static_cast<unsigned char>(color.g);
			pixels[offset + 2] = static_cast<unsigned char>(color.b);
		}
	}
	return UploadTexture(width, height, pixels.data());
}

// ===== 애니메이션 / 그리기 =====

void StartAnime(float elapsedTime)
{
	const float step = 65.f * elapsedTime;
	angleX = glm::mod(angleX + rotateX * step, 360.f);
	angleY = glm::mod(angleY + rotateY * step, 360.f);
}

void DrawVertices(const Face& face, GLuint texture)
{
	// 유닛 0에 이 면의 텍스처를 묶고, VBO에서 이 면의 정점 범위만 그린다.
	glBindTexture(GL_TEXTURE_2D, texture);
	glDrawArrays(GL_TRIANGLES, face.first, face.count);
}

void DrawObject(const vector<Face>& faces)
{
	for (size_t i = 0; i < faces.size(); ++i)
		DrawVertices(faces[i], faceTextures[i]);
}

void DrawScene()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(shaderProgramID);
	glBindVertexArray(vao);

	// 배경은 먼저 그린다. 배경의 깊이가 도형을 가리지 않도록 깊이 검사를 잠시 끈다.
	glDisable(GL_DEPTH_TEST);
	const glm::mat4 identity(1.f);
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity));
	glUniform1f(alphaLocation, 1.f);
	DrawVertices(backgroundFace, backgroundTexture);
	glEnable(GL_DEPTH_TEST);

	glm::mat4 model = glm::rotate(glm::mat4(1.f), glm::radians(angleX), glm::vec3(1.f, 0.f, 0.f));
	model = glm::rotate(model, glm::radians(angleY), glm::vec3(0.f, 1.f, 0.f));
	const glm::mat4 transform = projection * view * model;
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));

	const vector<Face>& faces = drawCube ? cubeFaces : pyramidFaces;
	glUniform1f(alphaLocation, blendOn ? objectAlpha : 1.f);
	if (blendOn)
	{
		glEnable(GL_BLEND);
		glDepthMask(GL_FALSE);
		// 볼록한 도형의 뒷면을 먼저 섞고, 앞면을 그 결과 위에 섞는다.
		glCullFace(GL_FRONT);
		DrawObject(faces);
		glCullFace(GL_BACK);
		DrawObject(faces);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}
	else
		DrawObject(faces);
}

void keyCallback(GLFWwindow* window, int key, int, int action, int mods)
{
	if (action != GLFW_PRESS)
		return;

	const int direction = (mods & GLFW_MOD_SHIFT) ? -1 : 1;
	switch (key)
	{
	case GLFW_KEY_C:
		drawCube = true;
		break;
	case GLFW_KEY_P:
		drawCube = false;
		break;
	case GLFW_KEY_X:
		rotateX = rotateX == direction ? 0 : direction;
		break;
	case GLFW_KEY_Y:
		rotateY = rotateY == direction ? 0 : direction;
		break;
	case GLFW_KEY_B:
		blendOn = !blendOn;
		break;
	case GLFW_KEY_EQUAL:
	case GLFW_KEY_KP_ADD:
		objectAlpha = glm::min(1.f, objectAlpha + 0.05f);
		break;
	case GLFW_KEY_MINUS:
	case GLFW_KEY_KP_SUBTRACT:
		objectAlpha = glm::max(0.3f, objectAlpha - 0.05f);
		break;
	case GLFW_KEY_S:
		drawCube = true;
		angleX = 23.f;
		angleY = -32.f;
		rotateX = rotateY = 0;
		blendOn = false;
		objectAlpha = 0.55f;
		break;
	case GLFW_KEY_Q:
	case GLFW_KEY_ESCAPE:
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		break;
	}
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
	glViewport(0, 0, width, height);
	if (width > 0 && height > 0)
		projection = glm::perspective(glm::radians(46.f), static_cast<float>(width) / height, 0.1f, 20.f);
}
