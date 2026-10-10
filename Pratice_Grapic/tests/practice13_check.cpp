// 별도 검증 프로그램. 실습 프로젝트의 빌드 항목에는 추가하지 않는다.
// x64 Native Tools Command Prompt에서 Pratice_Grapic 폴더로 이동한 뒤 실행:
// cl /nologo /EHsc /std:c++20 /utf-8 /MD /Iexternal /Iexternal/glew-2.3.1/include
//    /Iexternal/glfw/include tests/practice13_check.cpp read_file.cpp
//    /Fex64/Debug/practice13_check.exe /Fox64/Debug/ /link
//    /LIBPATH:external/glew-2.3.1/lib/Release/x64 /LIBPATH:external/glfw/lib
//    glew32.lib glfw3.lib opengl32.lib user32.lib gdi32.lib shell32.lib
// x64\Debug\practice13_check.exe

// main 이름만 바꿔 실제 실습의 함수와 데이터를 검증에 그대로 사용한다.
#define main Practice13Main
#include "../Pratice_13.cpp"
#undef main
#include <cassert>
#include <fstream>

const int testSize = 400;

vector<unsigned char> ReadFrame()
{
	vector<unsigned char> pixels(testSize * testSize * 3);
	glReadPixels(0, 0, testSize, testSize, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	assert(glGetError() == GL_NO_ERROR);
	return pixels;
}

int CountColor(const vector<unsigned char>& pixels, int face)
{
	int count = 0;
	for (size_t i = 0; i < pixels.size(); i += 3)
	{
		if (pixels[i] == faceColors[face].r * 255 &&
			pixels[i + 1] == faceColors[face].g * 255 &&
			pixels[i + 2] == faceColors[face].b * 255)
			++count;
	}
	return count;
}

void SavePreview(const vector<unsigned char>& pixels)
{
	// PPM은 헤더와 RGB 바이트만으로 저장할 수 있는 간단한 이미지 형식이다.
	ofstream file("x64/Debug/practice13_preview.ppm", ios::binary);
	assert(file.is_open());
	file << "P6\n" << testSize << ' ' << testSize << "\n255\n";
	// OpenGL의 아래쪽 원점을 이미지의 위쪽 원점으로 뒤집는다.
	for (int y = testSize - 1; y >= 0; --y)
		file.write(reinterpret_cast<const char*>(pixels.data() + y * testSize * 3), testSize * 3);
}

int main()
{
	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // 검증용 창은 화면에 표시하지 않는다.
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(testSize, testSize, "Practice 13 check", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {} // GLEW 초기화 때 생길 수 있는 기존 오류를 비운다.
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID != 0);
	InitVertex();
	assert(rectVertices.size() == 36 && axisVertices.size() == 6);
	assert(pyramidVertices.size() == 18);
	InitVertex();
	assert(rectVertices.size() == 36 && pyramidVertices.size() == 18);

	const glm::vec3 expectedPyramidPositions[18]{
		{ 1, -1, 1 }, { 0, 1, 0 }, { -1, -1, 1 },
		{ -1, -1, 1 }, { 0, 1, 0 }, { -1, -1, -1 },
		{ -1, -1, -1 }, { 1, -1, -1 }, { 1, -1, 1 },
		{ -1, -1, -1 }, { 1, -1, 1 }, { -1, -1, 1 },
		{ 1, -1, -1 }, { 0, 1, 0 }, { 1, -1, 1 },
		{ -1, -1, -1 }, { 0, 1, 0 }, { 1, -1, -1 }
	};
	for (int vertexIndex = 0; vertexIndex < 18; ++vertexIndex)
		assert(pyramidVertices[vertexIndex].pos == expectedPyramidPositions[vertexIndex]);

	const int expectedFirstIndices[5]{ 0, 3, 6, 12, 15 };
	const int expectedVertexCounts[5]{ 3, 3, 6, 3, 3 };
	for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
	{
		assert(pyramidFaces[faceIndex].first == expectedFirstIndices[faceIndex]);
		assert(pyramidFaces[faceIndex].count == expectedVertexCounts[faceIndex]);
		int firstVertexIndex = expectedFirstIndices[faceIndex];
		int endVertexIndex = firstVertexIndex + expectedVertexCounts[faceIndex];
		for (int vertexIndex = firstVertexIndex; vertexIndex < endVertexIndex; ++vertexIndex)
			assert(pyramidVertices[vertexIndex].color == pyramidFaceColors[faceIndex]);
	}
	InitVertexBuffer();
	transformLocation = glGetUniformLocation(shaderProgramID, "uTransform");
	assert(transformLocation >= 0);
	projection = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, -2.0f, 2.0f);
	rotation = glm::rotate(glm::mat4(1.0f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	rotation = glm::rotate(rotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	glViewport(0, 0, testSize, testSize);
	glEnable(GL_DEPTH_TEST);
	DrawScene();
	vector<unsigned char> fullCube = ReadFrame();
	// 전체 육면체는 위/앞/왼쪽만 보이고 뒤쪽 세 면은 가려져야 한다.
	for (int face = 0; face < 6; ++face)
	{
		if (face < 3)
			assert(CountColor(fullCube, face) > 1000);
		else
			assert(CountColor(fullCube, face) == 0);
	}
	SavePreview(fullCube);

	for (int key = GLFW_KEY_1; key <= GLFW_KEY_6; ++key)
	{
		keyCallback(window, key, 0, GLFW_PRESS, 0);
		DrawScene();
		vector<unsigned char> image = ReadFrame();
		// 각 숫자 키에서 실제 화면에 해당 면만 표시되는지 확인한다.
		for (int face = 0; face < 6; ++face)
		{
			if (face == keyToFace[key - GLFW_KEY_1])
				assert(CountColor(image, face) > 1000);
			else
				assert(CountColor(image, face) == 0);
		}
	}
	// 키를 놓아도 선택한 면이 유지되어야 한다.
	keyCallback(window, GLFW_KEY_1, 0, GLFW_RELEASE, 0);
	assert(visibleFaces[0]);
	for (int i = 1; i < 6; ++i)
		assert(!visibleFaces[i]);

	gen.seed(13); // 검증에서만 시드를 고정하여 실행 결과를 재현한다.
	for (int attempt = 0; attempt < 30; ++attempt)
	{
		keyCallback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);
		int selected = 0;
		for (bool visible : visibleFaces)
			selected += visible;
		assert(selected == 2);
		DrawScene();
		vector<unsigned char> image = ReadFrame();
		int rendered = 0;
		for (int face = 0; face < 6; ++face)
		{
			int count = CountColor(image, face);
			assert(visibleFaces[face] || count == 0);
			if (count > 0)
				++rendered;
		}
		assert(rendered == 2);
	}

	const int pyramidColorIndices[5]{ 2, 5, 3, 1, 4 };
	const int pyramidKeys[4]{ GLFW_KEY_7, GLFW_KEY_8, GLFW_KEY_9, GLFW_KEY_0 };
	const int expectedPyramidFaces[4]{ 0, 1, 3, 4 };
	for (int keyIndex = 0; keyIndex < 4; ++keyIndex)
	{
		keyCallback(window, pyramidKeys[keyIndex], 0, GLFW_PRESS, 0);
		assert(drawPyramid && !drawRect);
		assert(!visibleFaces[2] && !visibleFaces[5]);
		DrawScene();
		vector<unsigned char> image = ReadFrame();
		int expectedFace = expectedPyramidFaces[keyIndex];
		for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
		{
			int colorIndex = pyramidColorIndices[faceIndex];
			int pixelCount = CountColor(image, colorIndex);
			if (faceIndex == expectedFace)
			{
				assert(visibleFaces[faceIndex]);
				assert(pixelCount > 100);
			}
			else
			{
				assert(!visibleFaces[faceIndex]);
				assert(pixelCount == 0);
			}
		}
	}
	for (int attempt = 0; attempt < 100; ++attempt)
	{
		keyCallback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);
		assert(drawPyramid && !drawRect);
		assert(!visibleFaces[5]);
		int selected = 0;
		for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
			selected += visibleFaces[faceIndex];
		assert(selected == 2);
		DrawScene();
		vector<unsigned char> image = ReadFrame();
		int rendered = 0;
		for (int faceIndex = 0; faceIndex < 5; ++faceIndex)
		{
			int colorIndex = pyramidColorIndices[faceIndex];
			int pixelCount = CountColor(image, colorIndex);
			assert(visibleFaces[faceIndex] || pixelCount == 0);
			if (pixelCount > 0)
				++rendered;
		}
		assert(rendered >= 1);
	}
	keyCallback(window, GLFW_KEY_1, 0, GLFW_PRESS, 0);
	assert(drawRect && !drawPyramid);
	keyCallback(window, GLFW_KEY_A, 0, GLFW_PRESS, 0);
	DrawScene();
	assert(ReadFrame() == fullCube); // 깊이 버퍼를 지우고 전체 모양으로 복원하는지 확인한다.

	// 삼각형을 반대 순서로 그려도 같은 결과여야 한다: 깊이 검사 검증.
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glm::mat4 transform = projection * rotation;
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	DrawVertices(axisVao, 6, GL_LINES);
	transform = transform * glm::scale(glm::mat4(1.0f), glm::vec3(cubeSize));
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
	glBindVertexArray(rectVao);
	for (int face = 5; face >= 0; --face)
		glDrawArrays(GL_TRIANGLES, cubeFaces[face].first, cubeFaces[face].count);
	assert(ReadFrame() == fullCube);

	framebufferSizeCallback(window, 1200, 800);
	GLint viewport[4]{};
	glGetIntegerv(GL_VIEWPORT, viewport);
	assert(viewport[0] == 200 && viewport[1] == 0 && viewport[2] == 800 && viewport[3] == 800);
	framebufferSizeCallback(window, 600, 900);
	glGetIntegerv(GL_VIEWPORT, viewport);
	assert(viewport[0] == 0 && viewport[1] == 150 && viewport[2] == 600 && viewport[3] == 600);
	keyCallback(window, GLFW_KEY_ESCAPE, 0, GLFW_PRESS, 0);
	assert(glfwWindowShouldClose(window));
	glDeleteBuffers(1, &rectVbo);
	glDeleteBuffers(1, &axisVbo);
	glDeleteBuffers(1, &pyramidVbo);
	glDeleteVertexArrays(1, &rectVao);
	glDeleteVertexArrays(1, &axisVao);
	glDeleteVertexArrays(1, &pyramidVao);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
	cout << "PASS: cube/pyramid geometry, 7/8/9/0 side faces, C-key ranges, mode switching, depth\n";
}
