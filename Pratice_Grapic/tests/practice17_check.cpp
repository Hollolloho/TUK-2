#define GLEW_STATIC
#define main Practice17Main
#include "../Pratice_17.cpp"
#undef main
#include <cassert>
#include <fstream>

bool Near(const glm::vec3& first, const glm::vec3& second)
{
	return glm::length(first - second) < 0.0001f;
}

vector<unsigned char> ReadFrame(const char* path = nullptr)
{
	DrawScene();
	vector<unsigned char> pixels(600 * 600 * 3);
	glReadPixels(0, 0, 600, 600, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	assert(glGetError() == GL_NO_ERROR);
	if (path)
	{
		ofstream file(path, ios::binary);
		file << "P6\n600 600\n255\n";
		for (int y = 599; y >= 0; --y)
			file.write(reinterpret_cast<const char*>(pixels.data() + y * 600 * 3), 600 * 3);
	}
	return pixels;
}

int main()
{
	ResetScene();
	assert(InitVertex());
	assert(cubeVertexInfo.vertexCount == 36 && pyramidVertexInfo.vertexCount == 18 && sphereVertexInfo.vertexCount == 2880);
	for (int i = sphereVertexInfo.startVertex; i < sphereVertexInfo.startVertex + sphereVertexInfo.vertexCount; i += 3)
	{
		assert(abs(glm::length(vertices[i].pos) - 1.f) < 0.0001f);
		assert(glm::length(glm::cross(vertices[i + 1].pos - vertices[i].pos,
			vertices[i + 2].pos - vertices[i].pos)) > 0.0001f);
	}

	keyCallback(nullptr, GLFW_KEY_1, 0, GLFW_PRESS, 0);
	glm::vec3 original = shapePos[0];
	glm::vec3 other = shapePos[1];
	keyCallback(nullptr, GLFW_KEY_X, 0, GLFW_PRESS, 0);
	assert(shapeRotation[0] != glm::mat4(1.f) && shapeRotation[1] == glm::mat4(1.f));
	assert(shapePos[0] == original && shapePos[1] == other);
	keyCallback(nullptr, GLFW_KEY_X, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(Near(glm::vec3(shapeRotation[0][1]), glm::vec3(0.f, 1.f, 0.f)));
	keyCallback(nullptr, GLFW_KEY_Y, 0, GLFW_PRESS, 0);
	assert(shapeRotation[1] == glm::mat4(1.f));
	keyCallback(nullptr, GLFW_KEY_R, 0, GLFW_PRESS, 0);
	assert(!Near(shapePos[0], original) && shapePos[1] == other);
	assert(abs(glm::length(shapePos[0]) - glm::length(original)) < 0.0001f);
	keyCallback(nullptr, GLFW_KEY_R, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(Near(shapePos[0], original));
	keyCallback(nullptr, GLFW_KEY_A, 0, GLFW_PRESS, 0);
	assert(Near(shapePos[0], original) && shapeScale[0] > 1.f && shapeScale[1] == 1.f);
	keyCallback(nullptr, GLFW_KEY_A, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	keyCallback(nullptr, GLFW_KEY_B, 0, GLFW_PRESS, 0);
	assert(Near(shapePos[0], original * 1.1f));
	keyCallback(nullptr, GLFW_KEY_B, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(Near(shapePos[0], original));
	keyCallback(nullptr, GLFW_KEY_D, 0, GLFW_PRESS, 0);
	assert(shapePos[0].x < original.x);
	keyCallback(nullptr, GLFW_KEY_D, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	keyCallback(nullptr, GLFW_KEY_E, 0, GLFW_PRESS, 0);
	assert(shapePos[0].y > original.y);
	keyCallback(nullptr, GLFW_KEY_E, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(Near(shapePos[0], original));
	keyCallback(nullptr, GLFW_KEY_2, 0, GLFW_PRESS, 0);
	keyCallback(nullptr, GLFW_KEY_A, 0, GLFW_PRESS, 0);
	assert(abs(shapeScale[0] - 1.f) < 0.0001f && shapeScale[1] > 1.f);
	keyCallback(nullptr, GLFW_KEY_3, 0, GLFW_PRESS, 0);
	keyCallback(nullptr, GLFW_KEY_E, 0, GLFW_REPEAT, 0);
	assert(shapePos[0].y > 0.f && shapePos[1].y > 0.f);

	ResetScene();
	selectedShape = 1; // t/u/v는 선택과 관계없이 두 도형 모두에 적용한다.
	keyCallback(nullptr, GLFW_KEY_T, 0, GLFW_PRESS, 0);
	StartAnime(1.f);
	assert(Near(shapePos[0], glm::vec3(0.f)) && Near(shapePos[1], glm::vec3(0.f)));
	StartAnime(1.f);
	assert(!tradeShape && Near(shapePos[0], other) && Near(shapePos[1], original));
	ResetScene();
	keyCallback(nullptr, GLFW_KEY_U, 0, GLFW_PRESS, 0);
	StartAnime(1.f);
	assert(shapePos[0].y > 0.5f && shapePos[1].y < -0.5f);
	StartAnime(5.f);
	assert(!tradeShape && Near(shapePos[0], other) && Near(shapePos[1], original));
	keyCallback(nullptr, GLFW_KEY_V, 0, GLFW_PRESS, 0);
	StartAnime(0.5f);
	assert(shapeScale[0] > 1.f && shapeScale[1] < 1.f);
	assert(abs(glm::length(shapePos[0]) - 0.7f) < 0.0001f);
	assert(shapeRotation[0] != glm::mat4(1.f) && shapeRotation[1] != glm::mat4(1.f));
	keyCallback(nullptr, GLFW_KEY_V, 0, GLFW_PRESS, 0);
	glm::vec3 paused = shapePos[0];
	float pausedScale = shapeScale[0];
	StartAnime(2.f);
	assert(shapePos[0] == paused && shapeScale[0] == pausedScale);
	keyCallback(nullptr, GLFW_KEY_C, 0, GLFW_PRESS, 0);
	assert(shapeType[0] == 1 && shapeType[1] == 2);
	keyCallback(nullptr, GLFW_KEY_S, 0, GLFW_PRESS, 0);
	assert(selectedShape == 3 && shapeType[0] == 0 && shapeType[1] == 1);
	assert(!tradeShape && !scaleRotate && shapeScale[0] == 1.f);

	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(600, 600, "Practice17 check", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {}
	glEnable(GL_DEPTH_TEST);
	framebufferSizeCallback(window, 600, 600);
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID);
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	assert(transformLocation >= 0);
	InitVertexBuffer();
	GLint components{};
	glBindVertexArray(vao);
	glGetVertexAttribiv(glGetAttribLocation(shaderProgramID, "aPosition"), GL_VERTEX_ATTRIB_ARRAY_SIZE, &components);
	assert(components == 3);
	vector<unsigned char> initial = ReadFrame("x64/checks/practice17_initial.ppm");
	int colored{};
	for (unsigned char value : initial)
		colored += value != 255;
	assert(colored > 10000);
	keyCallback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);
	assert(ReadFrame("x64/checks/practice17_shapes.ppm") != initial);
	keyCallback(window, GLFW_KEY_U, 0, GLFW_PRESS, 0);
	StartAnime(1.f);
	assert(ReadFrame("x64/checks/practice17_trade.ppm") != initial);
	keyCallback(window, GLFW_KEY_Q, 0, GLFW_PRESS, 0);
	assert(glfwWindowShouldClose(window));
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	cout << "Practice17: transforms, keys, animations, shaders and rendering passed\n";
}
