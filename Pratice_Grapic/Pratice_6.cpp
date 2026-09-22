#include "general.h"
#include <random>
#include <vector>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const int maxRt = 10;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.0f, 1.0f);
uniform_real_distribution<float> pos(-1.f, 1.f);
uniform_real_distribution<float> rtSize(0.1f, 0.4f);
uniform_int_distribution<int> cnt(5, 10);

int idx{};

struct RGB
{
	float r, g, b;
};

struct RECT
{
	float centerX, centerY;
	float width, height;
	float dirX, dirY;
	bool active = false;
	RGB color;
};

vector<RECT> rects;
vector<RECT> splitRects;

void InitRect();
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods);

int main()
{
	if (!glfwInit())
	{
		cerr << "GLFW 초기화 실패" << endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

	GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL", nullptr, nullptr);

	if (!window)
	{
		cerr << "윈도우 생성 실패" << endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetKeyCallback(window, InputKey);
	glfwSetMouseButtonCallback(window, MouseButtonCallback);

	glewExperimental = GL_TRUE;

	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW 초기화 실패" << endl;
		return -1;
	}

	glViewport(0, 0, 800, 600);	//윈도우에 보이는 영역
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f); //RGB 흰색

	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		glClear(GL_COLOR_BUFFER_BIT);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void InitRect()
{
	int count = cnt(gen);

	for (int i = 0; i < count; ++i)
	{
		RECT rt{};
		rt.active = true;
		rt.centerX = pos(gen);
		rt.centerY = pos(gen);

		float size_rt = rtSize(gen) / 2;

		rt.width = size_rt;
		rt.height = size_rt;

		rt.color = { cor(gen), cor(gen), cor(gen) };

		++idx;
	}
}