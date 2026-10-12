#define GLEW_STATIC
#define main Practice16Main
#include "../Pratice_16.cpp"
#undef main
#include <cassert>
#include <cmath>

vector<unsigned char> ReadFrame()
{
	DrawScene();
	vector<unsigned char> pixels(320 * 320 * 3);
	glReadPixels(0, 0, 320, 320, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	assert(glGetError() == GL_NO_ERROR);
	return pixels;
}

void CheckDrawingStates()
{
	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(320, 320, "Practice16 check", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {}
	glViewport(0, 0, 320, 320);
	glEnable(GL_DEPTH_TEST);
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID);
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	InitVertex();
	InitVertexBuffer();
	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	rotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	axisRotation = rotation;

	openAngle = 0.0f;
	oneFaceAngle = 0.0f;
	openPyramid = false;
	openOnePyramid = false;
	vector<unsigned char> closedFrame = ReadFrame();
	oneFaceAngle = 45.0f;
	openOnePyramid = true;
	openOneFace = true;
	vector<unsigned char> openingFrame = ReadFrame();
	assert(openingFrame != closedFrame);
	// 같은 각도라면 열기·닫기 방향 전환이 그리기에 영향을 주지 않는다.
	openOneFace = false;
	assert(ReadFrame() == openingFrame);
	keyCallback(window, GLFW_KEY_7, 0, GLFW_PRESS, 0);
	assert(!openOnePyramid && ReadFrame() == openingFrame);
	StartAnime(0.5f);
	assert(oneFaceAngle == 45.0f && ReadFrame() == openingFrame);

	oneFaceAngle = 0.0f;
	openAngle = 45.0f;
	openPyramid = true;
	vector<unsigned char> allOpenFrame = ReadFrame();
	assert(allOpenFrame != closedFrame);
	keyCallback(window, GLFW_KEY_6, 0, GLFW_PRESS, 0);
	assert(!openPyramid && ReadFrame() == allOpenFrame);
	StartAnime(0.5f);
	assert(openAngle == 45.0f && ReadFrame() == allOpenFrame);
	glfwDestroyWindow(window);
	glfwTerminate();
}
int main()
{
	// 기본 변환은 애니메이션 실행 여부와 관계없이 현재 각도를 유지한다.
	openAngle = 45.0f;
	glm::mat4 expected(1.0f);
	openPyramid = true;
	TransformPyramidFace(0, expected);
	openPyramid = false;
	openOnePyramid = true;
	glm::mat4 paused(1.0f);
	TransformPyramidFace(0, paused);
	assert(paused == expected);
	glm::mat4 base(1.0f);
	TransformPyramidFace(2, base);
	assert(base == glm::mat4(1.0f));
	openAngle = 0.0f;
	for (int face = 0; face < 5; ++face)
	{
		glm::mat4 closed(1.0f);
		TransformPyramidFace(face, closed);
		for (int column = 0; column < 4; ++column)
			for (int row = 0; row < 4; ++row)
				assert(std::isfinite(closed[column][row]));
		assert(closed == glm::mat4(1.0f));
	}

	// 앞 -> 왼쪽 -> 오른쪽 -> 뒤 순서로 열고 닫으며 바닥은 선택하지 않는다.
	const int order[] = {0, 1, 3, 4, 0};
	for (int step = 0; step < 4; ++step)
	{
		assert(sequenceNum == order[step]);
		assert(openOneFace && oneFaceAngle == 0.0f);
		OpenOneFace(2.0f);
		assert(!openOneFace && oneFaceAngle == 90.0f);
		for (int face = -1; face <= 5; ++face)
		{
			glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(2, 3, 4));
			glm::mat4 original = transform;
			RotationOneFace(face, transform);
			bool selected = face == sequenceNum;
			assert(selected == (face == sequenceNum));
			if (selected)
			{
				const glm::vec3 openedApex[5] = {
					{0, 0, 3}, {-3, 0, 0}, {0, 1, 0}, {3, 0, 0}, {0, 0, -3}
				};
				glm::vec3 apex(transform * glm::vec4(0, 1, 0, 1));
				assert(glm::length(apex - (openedApex[face] + glm::vec3(2, 3, 4))) < 0.00001f);
				// 전체 면 각도를 바꿔도 한 면 열기 행렬은 영향을 받지 않는다.
				openAngle = 137.0f;
				glm::mat4 independent = original;
				RotationOneFace(face, independent);
				assert(independent == transform);
			}
			else
			{
				assert(transform == original);
			}
		}
		OpenOneFace(0.5f);
		assert(oneFaceAngle == 60.0f && sequenceNum == order[step]);
		OpenOneFace(2.0f);
		assert(oneFaceAngle == 0.0f && sequenceNum == order[step + 1]);
		for (int face = 0; face < 5; ++face)
			assert(openSequence[face] == (face == sequenceNum));
	}
	CheckDrawingStates();
}
