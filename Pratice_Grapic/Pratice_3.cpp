#include "general.h"
#include <algorithm>
#include <random>

using namespace std;

const int maxRt = 20;
const int makeRt = 10;
static bool mergedDuringDrag = false;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> uir(-0.75f, 0.75f);
uniform_real_distribution<float> color(0.0f, 1.0f);	// 색깔 
uniform_real_distribution<float> sizeRt(0.1f, 0.4f);	// 크기


struct RGB
{
	float r, g, b{};
};

struct RECT
{
	float centerX{};
	float centerY{};
	float width = 0.5f / 2.0f;
	float height = 0.5f / 2.0f;
	bool selected = false;
	bool active = false;
	RGB rgb{};
};

RECT rects[maxRt];

static int idx{};
static float offsetX, offsetY;
static int click = -1;

void RemoveRect(int index)
{
	for (int i = index; i < idx - 1; ++i)
	{
		rects[i] = rects[i + 1];
	}
	--idx;
	rects[idx] = {};

	if (click == index)
		click = -1;
	else if (click > index)
		--click;
}

void DrawRect()
{
	for (int i = 0; i < idx; ++i)
	{
		if (rects[i].active)
		{
			float left = rects[i].centerX - rects[i].width;
			float right = rects[i].centerX + rects[i].width;
			float top = rects[i].centerY + rects[i].height;
			float bottom = rects[i].centerY - rects[i].height;

			glColor3f(rects[i].rgb.r, rects[i].rgb.g, rects[i].rgb.b);
			glRectf(left, bottom, right, top);
		}
	}
}

int CheckMouse(double mouseX, double mouseY)
{
	for (int i = idx - 1; i >= 0; --i)
	{
		auto& rect = rects[i];
		if (!rect.active) continue;

		bool clicked =
			mouseX >= rect.centerX - rect.width &&
			mouseX <= rect.centerX + rect.width &&
			mouseY >= rect.centerY - rect.height &&
			mouseY <= rect.centerY + rect.height;

		if (clicked)
		{
			return i;
		}
	}

	return -1;
}

bool ColideRect(const RECT& a, const RECT& b)
{
	float aLeft = a.centerX - a.width;
	float aRight = a.centerX + a.width;
	float aBottom = a.centerY - a.height;
	float aTop = a.centerY + a.height;

	float bLeft = b.centerX - b.width;
	float bRight = b.centerX + b.width;
	float bBottom = b.centerY - b.height;
	float bTop = b.centerY + b.height;

	bool check = aLeft < bRight && bLeft < aRight &&
		aBottom < bTop && bBottom < aTop;

	return check;
}

void ConvertMousePosition(GLFWwindow* window, double& x, double& y)
{
	int windowWidth, windowHeight;
	glfwGetWindowSize(window, &windowWidth, &windowHeight);

	x = x / windowWidth * 2.0 - 1.0;
	y = 1.0 - y / windowHeight * 2.0;
}

void CursorPositionCallback(GLFWwindow* window, double x, double y)
{
	if (click == -1 ||
		glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS)
		return;

	ConvertMousePosition(window, x, y);

	rects[click].centerX = static_cast<float>(x + offsetX);
	rects[click].centerY = static_cast<float>(y + offsetY);

	for (int i = 0; i < idx; ++i)
	{
		if (i == click) continue;
		else if (!rects[i].active) continue;

		if (!mergedDuringDrag && ColideRect(rects[click], rects[i]))
		{
			rects[click].rgb = { color(gen), color(gen), color(gen) };
			
			float mergedLeft = min(rects[click].centerX - rects[click].width,
				rects[i].centerX - rects[i].width);

			float mergedRight = max(rects[click].centerX + rects[click].width,
				rects[i].centerX + rects[i].width);

			float mergedBottom = min(rects[click].centerY - rects[click].height,
				rects[i].centerY - rects[i].height);

			float mergedTop = max(rects[click].centerY + rects[click].height,
				rects[i].centerY + rects[i].height);

			rects[click].centerX = (mergedRight + mergedLeft) / 2.0f;
			rects[click].centerY = (mergedBottom + mergedTop) / 2.0f;

			rects[click].width = (mergedRight - mergedLeft) / 2.0f;
			rects[click].height = (mergedTop - mergedBottom) / 2.0f;

			RECT merged = rects[click];
			merged.selected = false;

			int first = min(click, i);
			int second = max(click, i);

			RemoveRect(second);
			RemoveRect(first);

			rects[idx] = merged;
			click = idx;
			++idx;

			mergedDuringDrag = true;
			return;
		}
	}
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	// 왼쪽 버튼을 놓으면 드래그 종료
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
	{
		click = -1;
		return;
	}

	if (action != GLFW_PRESS)
		return;

	double mouseX, mouseY;
	glfwGetCursorPos(window, &mouseX, &mouseY);
	ConvertMousePosition(window, mouseX, mouseY);

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		mergedDuringDrag = false;

		for (int i = 0; i < idx; ++i)
		{
			rects[i].selected = false;
		}

		click = CheckMouse(mouseX, mouseY);

		if (click != -1)
		{
			rects[click].selected = true;
			offsetX = rects[click].centerX - mouseX;
			offsetY = rects[click].centerY - mouseY;
		}
	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{
		int check = CheckMouse(mouseX, mouseY);

		if (check != -1)
		{
			if (idx >= maxRt)
			{
				cerr << "전체 사각형 갯수 초과" << endl;
				return;
			}

			if (click != -1)rects[click].selected = false;

			click = -1;
			RemoveRect(check);

			for (int i = 0; i < 2; ++i)
			{
				rects[idx] = {};
				rects[idx].centerX = uir(gen);
				rects[idx].centerY = uir(gen);
				rects[idx].width = sizeRt(gen);
				rects[idx].height = sizeRt(gen);
				rects[idx].rgb = { color(gen), color(gen), color(gen) };
				rects[idx].active = true;
				++idx;
			}
		}
	}
}



void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;
	
	if (key == GLFW_KEY_A)
	{
		if (idx >= makeRt)
		{
			cerr << "사각형 생성 갯수 초과" << endl;
			return;
		}

		rects[idx] = {};
		rects[idx].centerX = uir(gen);
		rects[idx].centerY = uir(gen);
		rects[idx].rgb = { color(gen), color(gen), color(gen) };
		rects[idx].active = true;
		++idx;
	}
}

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
	glfwSetCursorPosCallback(window, CursorPositionCallback);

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

		DrawRect();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
