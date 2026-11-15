// 실습 26의 도형 전환, 사각뿔 애니메이션, 실제 렌더링을 검사한다.
#ifdef NDEBUG
#undef NDEBUG
#endif
#define main Practice26Main
#include "../Pratice26.cpp"
#undef main
#include <cassert>

void Press(int key)
{
	keyCallback(nullptr, key, 0, GLFW_PRESS, 0);
}

int main()
{
	assert(drawing[0] && !drawing[1]);
	for (int i = 0; i < 10; ++i)
	{
		Press(GLFW_KEY_N);
		assert(drawing[1] == (i % 2 == 0) && drawing[0] != drawing[1]);
		keyCallback(nullptr, GLFW_KEY_N, 0, GLFW_REPEAT, 0);
		keyCallback(nullptr, GLFW_KEY_N, 0, GLFW_RELEASE, 0);
		assert(drawing[1] == (i % 2 == 0));
	}
	Press(GLFW_KEY_6);
	assert(!openPyramid);
	Press(GLFW_KEY_F);
	StartAnime(0.5f);
	assert(frontFaceAngle == 30.f);
	Press(GLFW_KEY_N);
	Press(GLFW_KEY_6);
	StartAnime(0.5f);
	assert(openAngle == 30.f && frontFaceAngle == 30.f);
	Press(GLFW_KEY_N);
	StartAnime(0.5f);
	assert(openAngle == 30.f && frontFaceAngle == 60.f);
	Press(GLFW_KEY_N);
	StartAnime(0.5f);
	assert(openAngle == 60.f);
	Press(GLFW_KEY_6);
	StartAnime(2.f);
	assert(openAngle == 0.f);

	Press(GLFW_KEY_7);
	for (int nextFace : { 1, 3, 4, 0 })
	{
		StartAnime(1.5f);
		StartAnime(1.5f);
		assert(sequenceNum == nextFace && oneFaceAngle == 0.f);
	}
	Press(GLFW_KEY_8);
	StartAnime(3.f);
	assert(!tradeFace);
	assert(savedFaceTransforms[firstTradeFaceIndex] != glm::mat4(1.f));
	assert(savedFaceTransforms[secondTradeFaceIndex] != glm::mat4(1.f));
	Press(GLFW_KEY_9);
	StartAnime(2.f);
	assert(xAngle == 90.f && zAngle == 90.f);
	Press(GLFW_KEY_9);
	StartAnime(2.f);
	assert(xAngle == 0.f && zAngle == 0.f);
	Press(GLFW_KEY_R);
	assert(drawing[0] && !drawing[1]);
	assert(!openPyramid && !openOnePyramid && !tradeFace && !rotateUpFace);
	for (const auto& transform : savedFaceTransforms)
		assert(transform == glm::mat4(1.f));

	// 숨겨진 OpenGL 창으로 실제 그리기 경로까지 확인한다.
	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(256, 256, "Pratice26 test", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {}
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID != 0);
	InitVertex();
	InitVertexBuffer();
	assert(rectVertices.size() == 36 && pyramidVertices.size() == 18);
	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	axisRotation = rotation;
	glViewport(0, 0, 256, 256);
	auto capture = [] {
		DrawScene();
		vector<unsigned char> pixels(256 * 256 * 3);
		glReadPixels(0, 0, 256, 256, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
		assert(glGetError() == GL_NO_ERROR);
		return pixels;
	};
	const auto cube = capture();
	// 회전 중이거나 S/T를 다시 눌러 정지했어도 R로 원래 모양을 복원한다.
	for (int key : { GLFW_KEY_S, GLFW_KEY_T, GLFW_KEY_B })
	{
		for (bool pressAgain : { false, true })
		{
			Press(key);
			StartAnime(0.5f);
			assert(capture() != cube);
			if (pressAgain) Press(key);
			Press(GLFW_KEY_R);
			assert(capture() == cube);
			StartAnime(0.5f);
			assert(capture() == cube);
			assert(!startRotateZ && !rotationSide && !scaleDown && !scaleUp);
			assert(topRotation == glm::mat4(1.f) && rotateSide == glm::mat4(1.f));
			assert(originScale == 1.f && scaleMat == glm::mat4(1.f));
		}
	}
	Press(GLFW_KEY_N);
	const auto pyramid = capture();
	assert(cube != pyramid);
	Press(GLFW_KEY_N);
	assert(capture() == cube);
	Press(GLFW_KEY_N);
	assert(capture() == pyramid);
	for (int key : { GLFW_KEY_6, GLFW_KEY_7, GLFW_KEY_8, GLFW_KEY_9 })
	{
		Press(GLFW_KEY_R);
		Press(GLFW_KEY_N);
		Press(key);
		StartAnime(0.5f);
		assert(capture() != pyramid);
	}
	Press(GLFW_KEY_R);
	assert(capture() == cube);
	glDeleteBuffers(1, &axisVbo);
	glDeleteVertexArrays(1, &axisVao);
	glDeleteBuffers(1, &rectVbo);
	glDeleteVertexArrays(1, &rectVao);
	glDeleteBuffers(1, &pyramidVbo);
	glDeleteVertexArrays(1, &pyramidVao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	cout << "Practice 26 toggle, pyramid animation and rendering checks passed\n";
}
