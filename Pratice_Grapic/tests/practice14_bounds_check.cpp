#define main Practice14Main
#include "../Pratice_14.cpp"
#undef main
#include <cassert>

vector<unsigned char> ReadBoundsFrame()
{
	DrawScene();
	vector<unsigned char> pixels(320 * 320 * 3);
	glReadPixels(0, 0, 320, 320, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	assert(glGetError() == GL_NO_ERROR);
	return pixels;
}

void CheckVisibleVertices()
{
	glm::mat4 gpuTransform(1.f);
	glGetUniformfv(shaderProgramID, transformLocation, glm::value_ptr(gpuTransform));
	const vector<Vertex>& vertices = drawing[0] ? rectVertices : pyramidVertices;
	for (const Vertex& vertex : vertices)
	{
		const glm::vec4 clip = gpuTransform * glm::vec4(vertex.pos, 1.f);
		assert(clip.x >= -clip.w && clip.x <= clip.w);
		assert(clip.y >= -clip.w && clip.y <= clip.w);
		assert(clip.z >= -clip.w && clip.z <= clip.w);
	}
}

int main()
{
	assert(glfwInit());
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(320, 320, "Practice 14 bounds check", nullptr, nullptr);
	assert(window);
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	assert(glewInit() == GLEW_OK);
	while (glGetError() != GL_NO_ERROR) {}
	shaderProgramID = MakeShaderProgram();
	assert(shaderProgramID);
	InitVertex();
	InitVertexBuffer();
	glViewport(0, 0, 320, 320);
	projection = glm::ortho(-1.f, 1.f, -1.f, 1.f, -2.f, 2.f);
	axisRotation = glm::rotate(glm::mat4(1.f), glm::radians(rotationX), glm::vec3(1, 0, 0));
	axisRotation = glm::rotate(axisRotation, glm::radians(rotationY), glm::vec3(0, 1, 0));
	const int keys[]{ GLFW_KEY_LEFT, GLFW_KEY_RIGHT, GLFW_KEY_UP, GLFW_KEY_DOWN };
	const int reverseKeys[]{ GLFW_KEY_RIGHT, GLFW_KEY_LEFT, GLFW_KEY_DOWN, GLFW_KEY_UP };
	for (int shape = 0; shape < 2; ++shape)
	{
		for (int orientation = 0; orientation < 3; ++orientation)
		{
			for (int direction = 0; direction < 4; ++direction)
			{
				keyCallback(window, GLFW_KEY_S, 0, GLFW_PRESS, 0);
				keyCallback(window, shape == 0 ? GLFW_KEY_C : GLFW_KEY_P, 0, GLFW_PRESS, 0);
				if (orientation == 1) rotation = glm::mat4(1.f);
				if (orientation == 2)
				{
					RotationXShape(0.7f);
					RotationYShape(1.1f);
				}
				const vector<unsigned char> initialFrame = ReadBoundsFrame();
				const glm::vec3 step = glm::vec3(axisRotation * glm::vec4(
					direction < 2 ? (direction == 0 ? -0.05f : 0.05f) : 0.f,
					direction >= 2 ? (direction == 2 ? 0.05f : -0.05f) : 0.f, 0.f, 0.f));
				keyCallback(window, keys[direction], 0, GLFW_PRESS, 0);
				assert(glm::length(objPos - step) < 0.000001f);
				assert(ReadBoundsFrame() != initialFrame);
				bool blocked = false;
				for (int press = 0; press < 200; ++press)
				{
					const glm::vec3 before = objPos;
					keyCallback(window, keys[direction], 0, GLFW_PRESS, 0);
					blocked = blocked || objPos == before;
					ReadBoundsFrame();
					CheckVisibleVertices();
				}
				assert(blocked);
				const glm::vec3 stoppedPos = objPos;
				const vector<unsigned char> stoppedFrame = ReadBoundsFrame();
				keyCallback(window, keys[direction], 0, GLFW_PRESS, 0);
				assert(objPos == stoppedPos && ReadBoundsFrame() == stoppedFrame);
				keyCallback(window, reverseKeys[direction], 0, GLFW_PRESS, 0);
				assert(glm::length(objPos - (stoppedPos - step)) < 0.000001f);
				assert(ReadBoundsFrame() != stoppedFrame);
				CheckVisibleVertices();
			}
		}
	}
	keyCallback(window, GLFW_KEY_S, 0, GLFW_PRESS, 0);
	assert(objPos == glm::vec3(0.f) && translation == glm::mat4(1.f));
	cout << "PASS: cube/pyramid, four directions, three rotations, boundary stop, reverse movement, rendered bounds and reset\n";
	GLuint buffers[]{ axisVbo, rectVbo, pyramidVbo };
	GLuint arrays[]{ axisVao, rectVao, pyramidVao };
	glDeleteBuffers(3, buffers);
	glDeleteVertexArrays(3, arrays);
	glDeleteProgram(shaderProgramID);
	glfwDestroyWindow(window);
	glfwTerminate();
}
