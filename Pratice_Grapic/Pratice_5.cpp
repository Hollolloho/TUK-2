#include "general.h"
#include <vector>
#include <random>

using namespace std;

random_device rd;
mt19937	gen(rd);
uniform_int_distribution <int> cnt(20, 40);
uniform_real_distribution<float> pos(-0.9f, 0.9f);
uniform_real_distribution<float> color(0.0f, 1.0f);

const float originWidth = 0.1f;
const float originHeight = 0.1f;
static int idx{};
struct RGB
{
	float r, g, b;
};

struct RECT
{
	float centerX;
	float centerY;
	float width;
	float height;
	bool active = false;
	RGB rgb;
};

RECT removeRt;
vector<RECT> rects{};
vector<vector<float>> originPos{};

void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void InitRect();
void DrawRect();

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

	GLFWwindow* window = glfwCreateWindow(1200, 800, "OpenGL", nullptr, nullptr);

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

	InitRect();
	DrawRect();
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


void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{

	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{

	}
}


void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_R)
	{

	}
}

void InitRect()
{
	int count = cnt(gen);
	RECT rt;

	for (idx = 0; idx < count; ++idx)
	{
		rt.width = originWidth;
		rt.height = originHeight;
		rt.centerX = pos(gen);
		rt.centerY = pos(gen);

		originPos.emplace_back(rt.centerX, rt.centerY);
		rt.rgb = { color(gen), color(gen), color(gen) };
		rt.active = true;

		rects[idx] = rt;
		++idx;
	}
}

void DrawRect()
{
	for (auto i : rects)
	{
		if (!i.active) continue;
			
		float leftRt = i.centerX - i.width;
		float rightRt = i.centerX + i.width;
		float topRt = i.centerY + i.height;	
		float bottomRt = i.centerY - i.height;

		glColor3f(i.rgb.r, i.rgb.g, i.rgb.g);
		glRectf(leftRt, bottomRt, rightRt, topRt);
	}
}