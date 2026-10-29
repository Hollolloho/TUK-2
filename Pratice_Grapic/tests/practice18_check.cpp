#define GLEW_STATIC
#define main Practice18Main
#include "../Pratice_18.cpp"
#undef main
#include <cassert>
#include <fstream>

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
	assert(sphereVertexInfo.vertexCount == 2880 && circleVertexInfo.vertexCount == 120);
	for (int i = 0; i < 3; ++i)
	{
		glm::vec3 pos = GetPlanetPosition(i);
		glm::vec3 normal(GetOrbitTransform(i) * glm::vec4(0.f, 1.f, 0.f, 0.f));
		assert(abs(glm::dot(pos, normal)) < 0.0001f);
		assert(abs(glm::length(pos) - orbitRadius[i]) < 0.0001f);
		glm::mat4 screenOrbit = rotation * GetMoonTransform(i);
		// 달의 초기 궤도에서 x/y 방향은 화면 깊이를 바꾸지 않는다.
		assert(abs(screenOrbit[0].z) < 0.0001f && abs(screenOrbit[1].z) < 0.0001f);
		glm::vec3 moonPos(GetMoonTransform(i) * glm::vec4(moonRadius[i], 0.f, 0.f, 1.f));
		assert(abs(glm::length(moonPos - pos) - moonRadius[i]) < 0.0001f);
		assert(planetColor[i] != centerColor && moonColor[i] != planetColor[i]);
	}
	StartAnime(1.f);
	assert(abs(orbitAngle[0] - 40.f) < 0.0001f && abs(orbitAngle[1] - 182.f) < 0.0001f);
	keyCallback(nullptr, GLFW_KEY_1, 0, GLFW_PRESS, 0);
	StartAnime(0.5f);
	assert(orbitScale > 1.f);
	StartAnime(10.f);
	assert(!changeOrbitRadius && abs(orbitScale - 1.3f) < 0.0001f);
	keyCallback(nullptr, GLFW_KEY_1, 0, GLFW_PRESS, 0);
	StartAnime(10.f);
	assert(!changeOrbitRadius && abs(orbitScale - 0.7f) < 0.0001f);
	keyCallback(nullptr, GLFW_KEY_2, 0, GLFW_PRESS, 0);
	StartAnime(0.5f);
	assert(centerScale > 1.f && centerColor != glm::vec3(0.15f, 0.3f, 1.f));
	keyCallback(nullptr, GLFW_KEY_2, 0, GLFW_PRESS, 0);
	float pausedScale = centerScale;
	glm::vec3 pausedColor = centerColor;
	StartAnime(2.f);
	assert(centerScale == pausedScale && centerColor == pausedColor);
	keyCallback(nullptr, GLFW_KEY_3, 0, GLFW_PRESS, 0);
	keyCallback(nullptr, GLFW_KEY_3, 0, GLFW_REPEAT, 0);
	StartAnime(1.f);
	assert(moonTiltAngle == 45.f);
	glm::mat4 tilted = rotation * GetMoonTransform(0);
	assert(abs(tilted[0].z) > 0.1f || abs(tilted[1].z) > 0.1f);
	keyCallback(nullptr, GLFW_KEY_3, 0, GLFW_PRESS, 0);
	StartAnime(1.f);
	assert(moonTiltAngle == 45.f);
	for (int i = 0; i < 3; ++i)
	{
		glm::vec3 moonPos(GetMoonTransform(i) * glm::vec4(moonRadius[i] * orbitScale, 0.f, 0.f, 1.f));
		assert(abs(glm::length(moonPos - GetPlanetPosition(i)) - moonRadius[i] * orbitScale) < 0.0001f);
	}
	keyCallback(nullptr, GLFW_KEY_P, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(perspectiveProjection && projection[2][3] == -1.f);
	keyCallback(nullptr, GLFW_KEY_P, 0, GLFW_PRESS, 0);
	assert(!perspectiveProjection && projection[3][3] == 1.f);
	keyCallback(nullptr, GLFW_KEY_M, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(wireModel);
	keyCallback(nullptr, GLFW_KEY_M, 0, GLFW_PRESS, 0);
	assert(!wireModel);
	keyCallback(nullptr, GLFW_KEY_W, 0, GLFW_PRESS, 0);
	assert(scenePos.x < 0.f);
	keyCallback(nullptr, GLFW_KEY_A, 0, GLFW_REPEAT, 0);
	keyCallback(nullptr, GLFW_KEY_S, 0, GLFW_PRESS, 0);
	assert(scenePos.y > 0.f);
	keyCallback(nullptr, GLFW_KEY_D, 0, GLFW_PRESS, 0);
	keyCallback(nullptr, GLFW_KEY_EQUAL, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(scenePos.z > 0.f);
	keyCallback(nullptr, GLFW_KEY_MINUS, 0, GLFW_PRESS, 0);
	assert(glm::length(scenePos) < 0.0001f);

	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(600, 600, "Practice18 check", nullptr, nullptr);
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
	colorLocation = glGetUniformLocation(shaderProgramID, "uColor");
	assert(transformLocation >= 0 && colorLocation >= 0);
	InitVertexBuffer();
	ResetScene();
	vector<unsigned char> initial = ReadFrame("x64/checks/practice18_ortho.ppm");
	int blue{}, green{}, orange{}, purple{}, red{}, cyan{}, yellow{};
	for (size_t i = 0; i < initial.size(); i += 3)
	{
		int r = initial[i], g = initial[i + 1], b = initial[i + 2];
		blue += b > r * 2 && b > g * 2;
		green += g > r * 2 && g > b * 2;
		orange += r > g * 1.5f && g > b * 2;
		purple += b > g * 2 && r > g * 2 && b > r;
		red += r > g * 3 && r > b * 3;
		cyan += b > r * 3 && g > r * 3 && g > b * 0.7f;
		yellow += r > b * 3 && g > b * 3 && g > r * 0.7f;
	}
	assert(blue > 50 && green > 50 && orange > 50 && purple > 50);
	assert(red > 10 && cyan > 10 && yellow > 10);
	keyCallback(window, GLFW_KEY_P, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	vector<unsigned char> perspective = ReadFrame("x64/checks/practice18_perspective.ppm");
	assert(perspective != initial);
	keyCallback(window, GLFW_KEY_M, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(ReadFrame("x64/checks/practice18_wire.ppm") != perspective);
	keyCallback(window, GLFW_KEY_M, 0, GLFW_PRESS, 0);
	keyCallback(window, GLFW_KEY_3, 0, GLFW_PRESS, 0);
	StartAnime(1.f);
	assert(ReadFrame("x64/checks/practice18_moon_tilt.ppm") != perspective);
	keyCallback(window, GLFW_KEY_Q, 0, GLFW_PRESS, 0);
	assert(glfwWindowShouldClose(window));
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	cout << "Practice18: orbit hierarchy, keys, animations, seven spheres and rendering passed\n";
}
