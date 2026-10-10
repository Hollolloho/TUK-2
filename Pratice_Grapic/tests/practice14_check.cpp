#define main Practice14Main
#include "../Pratice_14.cpp"
#undef main
#include <cassert>

vector<unsigned char> ReadFrame()
{
	DrawScene();
	vector<unsigned char> pixels(320 * 320 * 3);
	glReadPixels(0, 0, 320, 320, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	assert(glGetError() == GL_NO_ERROR);
	GLint polygonModes[2]{};
	glGetIntegerv(GL_POLYGON_MODE, polygonModes);
	assert(glGetError() == GL_NO_ERROR);
	assert(polygonModes[0] == GL_FILL);
	return pixels;
}

int CountDrawnPixels()
{
	vector<unsigned char> pixels = ReadFrame();
	int count = 0;
	for (size_t pixelIndex = 0; pixelIndex < pixels.size(); pixelIndex += 3)
	{
		if (pixels[pixelIndex] != 255 || pixels[pixelIndex + 1] != 255 || pixels[pixelIndex + 2] != 255)
			++count;
	}
	return count;
}

void CheckBackFaceToggle(GLFWwindow* window)
{
	assert(!state[0]);
	vector<unsigned char> disabledFrame = ReadFrame();
	assert(glIsEnabled(GL_DEPTH_TEST) == GL_TRUE);
	assert(glIsEnabled(GL_CULL_FACE) == GL_FALSE);
	keyCallback(window, GLFW_KEY_H, 0, GLFW_PRESS, 0);
	vector<unsigned char> enabledFrame = ReadFrame();
	assert(state[0] && glIsEnabled(GL_DEPTH_TEST) == GL_TRUE);
	assert(glIsEnabled(GL_CULL_FACE) == GL_TRUE);
	assert(enabledFrame != disabledFrame);
	keyCallback(window, GLFW_KEY_H, 0, GLFW_PRESS, 0);
	assert(ReadFrame() == disabledFrame);
	assert(!state[0] && glIsEnabled(GL_CULL_FACE) == GL_FALSE);
	assert(glIsEnabled(GL_DEPTH_TEST) == GL_TRUE);
	keyCallback(window, GLFW_KEY_H, 0, GLFW_PRESS, 0);
	assert(ReadFrame() == enabledFrame);
	keyCallback(window, GLFW_KEY_H, 0, GLFW_PRESS, 0);
}

void CheckRotation(GLFWwindow* window)
{
	glm::mat4 initialRotation = rotation;
	glm::mat4 initialAxisRotation = axisRotation;
	StartAnime(1.0f / 60.0f);
	assert(rotation == initialRotation);
	drawing[0] = false;
	drawing[1] = false;
	vector<unsigned char> axisFrame = ReadFrame();
	keyCallback(window, GLFW_KEY_X, 0, GLFW_PRESS, 0);
	StartAnime(1.0f / 60.0f);
	assert(startRotateX && rotation != initialRotation);
	assert(axisRotation == initialAxisRotation && ReadFrame() == axisFrame);
	keyCallback(window, GLFW_KEY_X, 0, GLFW_PRESS, 0);
	glm::mat4 stoppedRotation = rotation;
	StartAnime(0.25f);
	assert(!startRotateX && rotation == stoppedRotation);
	keyCallback(window, GLFW_KEY_Y, 0, GLFW_PRESS, 0);
	StartAnime(1.0f / 60.0f);
	assert(startRotateY && rotation != stoppedRotation);
	assert(axisRotation == initialAxisRotation && ReadFrame() == axisFrame);
	keyCallback(window, GLFW_KEY_Y, 0, GLFW_PRESS, 0);
	for (int shapeIndex = 0; shapeIndex < 2; ++shapeIndex)
	{
		drawing[0] = shapeIndex == 0;
		drawing[1] = shapeIndex == 1;
		rotation = initialRotation;
		vector<unsigned char> initialFrame = ReadFrame();
		startRotateX = true;
		startRotateY = true;
		StartAnime(0.25f);
		assert(ReadFrame() != initialFrame);
		glm::mat4 combinedRotation = rotation;
		rotation = initialRotation;
		startRotateY = false;
		StartAnime(0.25f);
		assert(rotation != combinedRotation);
		startRotateX = false;
		StartAnime(0.25f);
		glm::mat4 stoppedShapeRotation = rotation;
		StartAnime(0.25f);
		assert(rotation == stoppedShapeRotation);
	}
	rotation = initialRotation;
}

void CheckMovement(GLFWwindow* window)
{
	glm::vec3 leftStep = glm::vec3(axisRotation * glm::vec4(-0.05f, 0, 0, 0));
	for (int shapeIndex = 0; shapeIndex < 2; ++shapeIndex)
	{
		keyCallback(window, shapeIndex == 0 ? GLFW_KEY_C : GLFW_KEY_P, 0, GLFW_PRESS, 0);
		vector<unsigned char> initialFrame = ReadFrame();
		vector<unsigned char> previousFrame = initialFrame;
		for (int step = 1; step <= 2; ++step)
		{
			keyCallback(window, GLFW_KEY_LEFT, 0, GLFW_PRESS, 0);
			assert(glm::length(objPos - leftStep * static_cast<float>(step)) < 0.000001f);
			vector<unsigned char> movedFrame = ReadFrame();
			assert(movedFrame != previousFrame);
			glm::mat4 gpuTransform(1.0f);
			glGetUniformfv(shaderProgramID, transformLocation, glm::value_ptr(gpuTransform));
			glm::vec4 renderedCenter = gpuTransform * glm::vec4(0, 0, 0, 1);
			glm::vec4 expectedCenter = projection * glm::vec4(objPos, 1.0f);
			assert(glm::length(renderedCenter - expectedCenter) < 0.000001f);
			previousFrame = movedFrame;
		}
		keyCallback(window, GLFW_KEY_RIGHT, 0, GLFW_PRESS, 0);
		keyCallback(window, GLFW_KEY_RIGHT, 0, GLFW_PRESS, 0);
		assert(glm::length(objPos) < 0.000001f);
		assert(ReadFrame() == initialFrame);
		keyCallback(window, GLFW_KEY_RIGHT, 0, GLFW_PRESS, 0);
		assert(glm::length(objPos + leftStep) < 0.000001f);
		assert(ReadFrame() != initialFrame);
		keyCallback(window, GLFW_KEY_LEFT, 0, GLFW_PRESS, 0);
		assert(ReadFrame() == initialFrame);
	}
}

void CheckReset(GLFWwindow* window)
{
	vector<unsigned char> initialFrame;
	for (int shapeIndex = 0; shapeIndex < 2; ++shapeIndex)
	{
		keyCallback(window, GLFW_KEY_S, 0, GLFW_PRESS, 0);
		initialFrame = ReadFrame();
		keyCallback(window, shapeIndex == 0 ? GLFW_KEY_C : GLFW_KEY_P, 0, GLFW_PRESS, 0);
		keyCallback(window, GLFW_KEY_LEFT, 0, GLFW_PRESS, 0);
		keyCallback(window, GLFW_KEY_UP, 0, GLFW_PRESS, 0);
		keyCallback(window, GLFW_KEY_X, 0, GLFW_PRESS, 0);
		keyCallback(window, GLFW_KEY_Y, 0, GLFW_PRESS, 0);
		StartAnime(0.25f);
		assert(glm::length(objPos) > 0.0f && rotation != axisRotation);
		keyCallback(window, GLFW_KEY_S, 0, GLFW_PRESS, 0);
		assert(objPos == glm::vec3(0.0f));
		assert(translation == glm::mat4(1.0f));
		assert(rotation == axisRotation && !startRotateX && !startRotateY);
		StartAnime(1.0f / 60.0f);
		assert(ReadFrame() == initialFrame);
		keyCallback(window, GLFW_KEY_S, 0, GLFW_PRESS, 0);
		assert(ReadFrame() == initialFrame);
	}
}

int main()
{
	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(320, 320, "Practice 14 check", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {}
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID != 0);
	InitVertex();
	InitVertexBuffer();
	glViewport(0, 0, 320, 320);
	glEnable(GL_DEPTH_TEST);
	glCullFace(GL_BACK);
	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	axisRotation = rotation;
	assert(!cubeWireframe && !pyramidWireframe);
	cubeWireframe = true;
	pyramidWireframe = true;
	CheckBackFaceToggle(window);
	keyCallback(window, GLFW_KEY_P, 0, GLFW_PRESS, 0);
	CheckBackFaceToggle(window);
	keyCallback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);
	cubeWireframe = false;
	pyramidWireframe = false;
	int cubeSolidPixels = CountDrawnPixels();
	keyCallback(window, GLFW_KEY_W, 0, GLFW_PRESS, 0);
	assert(cubeWireframe && !pyramidWireframe);
	int cubeWirePixels = CountDrawnPixels();
	assert(cubeSolidPixels > cubeWirePixels * 2);
	keyCallback(window, GLFW_KEY_W, 0, GLFW_REPEAT, 0);
	keyCallback(window, GLFW_KEY_W, 0, GLFW_RELEASE, 0);
	assert(cubeWireframe);
	keyCallback(window, GLFW_KEY_P, 0, GLFW_PRESS, 0);
	int pyramidSolidPixels = CountDrawnPixels();
	keyCallback(window, GLFW_KEY_W, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(cubeWireframe && pyramidWireframe);
	int pyramidWirePixels = CountDrawnPixels();
	assert(pyramidSolidPixels > pyramidWirePixels * 2);
	keyCallback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);
	assert(CountDrawnPixels() == cubeWirePixels);
	keyCallback(window, GLFW_KEY_W, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
	assert(!cubeWireframe && pyramidWireframe);
	assert(CountDrawnPixels() == cubeSolidPixels);
	keyCallback(window, GLFW_KEY_P, 0, GLFW_PRESS, 0);
	assert(CountDrawnPixels() == pyramidWirePixels);
	keyCallback(window, GLFW_KEY_W, 0, GLFW_PRESS, 0);
	assert(!cubeWireframe && !pyramidWireframe);
	assert(CountDrawnPixels() == pyramidSolidPixels);
	CheckRotation(window);
	CheckMovement(window);
	CheckReset(window);
	cout << "PASS: immediate S reset, axis movement, rotation, fixed axes, culling and wire/solid\n";
	GLuint buffers[]{ axisVbo, rectVbo, pyramidVbo };
	GLuint arrays[]{ axisVao, rectVao, pyramidVao };
	glDeleteBuffers(3, buffers);
	glDeleteVertexArrays(3, arrays);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
}
