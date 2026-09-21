#include "general.h"
#include <vector>
#include <random>
#include <algorithm>

using namespace std;

random_device rd;
mt19937	gen(rd());
uniform_int_distribution <int> cnt(20, 40);
uniform_real_distribution<float> pos(-0.9f, 0.9f);
uniform_real_distribution<float> color(0.0f, 1.0f);

const float originWidth = 0.1f;
const float originHeight = 0.1f;
const int windowWidth = 1200;
const int windowHeight = 800;
bool dragging = false;
int idx{};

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
void ConvertWindowPos(double& mx, double& my);
bool AaBbColide(const RECT& select);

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

	glViewport(0, 0, windowWidth, windowHeight);	//윈도우에 보이는 영역
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f); //RGB 흰색

	InitRect();

	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		glClear(GL_COLOR_BUFFER_BIT);

		DrawRect();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}


void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (action != GLFW_PRESS)
	{
		dragging = false;
		removeRt.active = false;
	}

	if (button == GLFW_MOUSE_BUTTON_LEFT && !dragging)
	{
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertWindowPos(mx, my);

		removeRt.active = true;	
		removeRt.centerX = mx;
		removeRt.centerY = my;
		removeRt.rgb = { 0.f , 0.f, 0.f };
		removeRt.width = originWidth;
		removeRt.height = originHeight;
	}
	else if (button == GLFW_MOUSE_BUTTON_LEFT && dragging)
	{
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertWindowPos(mx, my);

		removeRt.centerX = mx;
		removeRt.centerY = my;
		
		for (const auto& i : rects)
		{
			AaBbColide();
		}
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
	rects.resize(40);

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
	for (const auto& i : rects)
	{
		if (!i.active) continue;
			
		float leftRt = i.centerX - i.width;
		float rightRt = i.centerX + i.width;
		float topRt = i.centerY + i.height;	
		float bottomRt = i.centerY - i.height;

		glColor3f(i.rgb.r, i.rgb.g, i.rgb.g);
		glRectf(leftRt, bottomRt, rightRt, topRt);
	}

	float removeleft = removeRt.centerX - removeRt.width;
	float removeRight = removeRt.centerX + removeRt.width;
	float removeTop = removeRt.centerY + removeRt.height;
	float removeBottom = removeRt.centerY - removeRt.height;

	glColor3f(removeRt.rgb.r, removeRt.rgb.g, removeRt.rgb.g);
	glRectf(removeleft, removeBottom, removeRight, removeTop);
}

void ConvertWindowPos(double& mx, double& my)
{
	mx = static_cast<float>(mx / windowWidth * 2.0 - 1.0);
	my = static_cast<float>(1.0 - my / windowHeight * 2.0);
}

bool AaBbColide(const RECT& select)
{
	auto rightRemove = removeRt.centerX + removeRt.width;
	auto leftRemove = removeRt.centerX - removeRt.width;
	auto bottomRemove = removeRt.centerY - removeRt.height;
	auto topRemove = removeRt.centerY + removeRt.height;

	auto leftSelect = select.centerX - select.width;
	auto rightSelect = select.centerX + select.width;
	auto topSelect = select.centerX - select.width;
	auto bottomSelect = select.centerX - select.width;

	return leftRemove <= rightSelect && topRemove >= bottomSelect
		|| leftSelect <= rightRemove && topSelect >= bottomRemove;
}