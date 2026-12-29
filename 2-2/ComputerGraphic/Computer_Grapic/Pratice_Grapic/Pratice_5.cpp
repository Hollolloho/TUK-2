#include "general.h"
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>

using namespace std;

random_device rd;
mt19937	gen(rd());
uniform_int_distribution <int> cnt(20, 40);
uniform_real_distribution<float> pos(-0.9f, 0.9f);
uniform_real_distribution<float> color(0.0f, 1.0f);

const float originWidth = 0.1f;
const float originHeight = 0.1f;
float removeWidth = 0.1f;
float removeHeight = 0.1f;
const float followSpeed = 15.0f;
const int windowWidth = 1200;
const int windowHeight = 800;
bool firstInit = true;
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

void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void InitRect();
void DrawRect();
void ConvertWindowPos(double& mx, double& my);
bool AaBbColide(const RECT& select);
void StartAnime(GLFWwindow* window, float deltaTime, float elapsedTime);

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
	double previousTime = glfwGetTime();
	const double startTime = previousTime;

	while (!glfwWindowShouldClose(window))
	{
		const double currentTime = glfwGetTime();
		const float deltaTime = static_cast<float>(currentTime - previousTime);
		const float elapsedTime = static_cast<float>(currentTime - startTime);
		previousTime = currentTime;

		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		StartAnime(window, deltaTime, elapsedTime);

		glClear(GL_COLOR_BUFFER_BIT);

		DrawRect();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void StartAnime(GLFWwindow* window, float deltaTime, float elapsedTime)
{
	if (!dragging || !removeRt.active) return;

	double mx, my;
	glfwGetCursorPos(window, &mx, &my);
	ConvertWindowPos(mx, my);

	const float targetX = static_cast<float>(mx);
	const float targetY = static_cast<float>(my);
	const float dx = targetX - removeRt.centerX;
	const float dy = targetY - removeRt.centerY;

	// 지수 보간은 남은 거리의 일정 비율을 이동하므로, 목표점에 가까워질수록 자연스럽게 감속한다.
	// -followSpeed는 e^(-kt) 형태로 남은 거리의 비율을 시간에 따라 감소시킨다.
	// deltaTime을 곱해 프레임률이 달라도 같은 속도로 목표점을 따라가게 한다.
	const float blend = 1.0f - expf(-followSpeed * deltaTime);
	removeRt.centerX += dx * blend;
	removeRt.centerY += dy * blend;

	int count{};
	for (auto& rect : rects)
	{
		if (rect.active && AaBbColide(rect))
		{
			removeRt.rgb = rect.rgb;
			rect.active = false;
			++count;
		}
	}

	if (count > 0)
	{
		removeRt.width += 0.005f * count;
		removeRt.height += 0.005f * count;
	}
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertWindowPos(mx, my);

		dragging = true;
		removeRt.active = true;	
		removeRt.centerX = static_cast<float>(mx);
		removeRt.centerY = static_cast<float>(my);
		removeRt.rgb = { 0.f , 0.f, 0.f };
		removeRt.width = removeWidth;
		removeRt.height = removeHeight;
	}
	else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
	{
		dragging = false;
		removeRt = {};
		for (auto& i : rects)
		{
			if (!i.active)
			{
				i.active = true;
			}
		}
	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
	{
		RECT newRt;
		newRt.active = true;
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertWindowPos(mx, my);

		newRt.centerX = static_cast<float>(mx);
		newRt.centerY = static_cast<float>(my);

		newRt.width = originWidth;
		newRt.height = originHeight;
		newRt.rgb = { color(gen), color(gen), color(gen) };

		if (idx < 40)
		{
			rects[idx] = newRt;
			++idx;
			
			removeWidth -= 0.01f;
			removeHeight -= 0.01f;

			if (removeWidth <= 0.05f)
			{
				removeWidth = 0.05f;
			}
			if (removeHeight <= 0.05f)
			{
				removeHeight = 0.05f;
			}
		}
		else
		{
			cerr << "갯수 초과" << endl;
		}
	}
}


void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (key == GLFW_KEY_R)
	{
		rects.clear();
		InitRect();
		removeWidth = 0.1f;
		removeHeight = 0.1f;
		dragging = false;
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

		glColor3f(i.rgb.r, i.rgb.g, i.rgb.b);
		glRectf(leftRt, bottomRt, rightRt, topRt);
	}

	if (removeRt.active)
	{
		float removeleft = removeRt.centerX - removeRt.width;
		float removeRight = removeRt.centerX + removeRt.width;
		float removeTop = removeRt.centerY + removeRt.height;
		float removeBottom = removeRt.centerY - removeRt.height;

		glColor3f(removeRt.rgb.r, removeRt.rgb.g, removeRt.rgb.b);
		glRectf(removeleft, removeBottom, removeRight, removeTop);
	}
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
	auto topSelect = select.centerY + select.height;
	auto bottomSelect = select.centerY - select.height;

	return leftRemove <= rightSelect && rightRemove >= leftSelect
		&& bottomRemove <= topSelect && topRemove >= bottomSelect;
}
