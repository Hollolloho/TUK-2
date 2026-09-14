#include "general.h"
#include <random>
#include <vector>

using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> dls(0.0f, 1.0f);

struct RGB
{
	float r, g, b;
};

struct RECT
{
	bool active = false;
	float centerX{};
	float centerY{};
	float width = 0.5f;
	float height = 0.5f;
	RGB color = { 1.0f, 0.0f, 0.0f };
};

RECT rects[4][5] = {};

void DrawRect(const vector<RGB>& rgb)
{
	for (int i = 0; i < 2; ++i)
	{
		for (int j = 0; j < 2; ++j)
		{
			auto color = rgb[i * 2 + j];
			glColor3f(color.r, color.g, color.b);
			glRectf(-1.0f + j, -1.0f + i, 0.0f + j, 0.0f + i);
		}
	}

	for (int index = 0; index < 4; ++index)
	{
		for (int slot = 0; slot < 5; ++slot)
		{
			const auto& rect = rects[index][slot];
			if (!rect.active) continue;

			float left = rect.centerX - rect.width / 2.0f;
			float bottom = rect.centerY - rect.height / 2.0f;

			uniform_real_distribution<float> pos1(-1.0f, 0.0f);
			uniform_real_distribution<float> pos2(0.0f, 1.0f);


			glColor3f(rect.color.r, rect.color.g, rect.color.b);
			glRectf(left, bottom, left + rect.width, bottom + rect.height);
		}
	}
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		double x, y;
		glfwGetCursorPos(window, &x, &y);
	}
}

void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (key >= GLFW_KEY_1 && key <= GLFW_KEY_4)
	{
		int index = key - GLFW_KEY_1;
		for (int slot = 0; slot < 5; ++slot)
		{
			auto& rect = rects[index][slot];
			if (!rect.active)
			{
				rect.centerX = -0.5f + (index % 2);
				rect.centerY = 0.5f - (index / 2);
				rect.active = true;
				break;
			}
		}
	}
	else if (key == GLFW_KEY_EQUAL)
	{

	}
	else if (key == GLFW_KEY_MINUS)
	{

	}
	else if (key == GLFW_KEY_C)
	{

	}
	else if (key == GLFW_KEY_R)
	{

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

	glewExperimental = GL_TRUE;

	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW 초기화 실패" << endl;
		return -1;
	}

	glViewport(0, 0, 800, 600);	//윈도우에 보이는 영역
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f); //RGB 흰색

	vector<RGB> rgb;
	rgb.reserve(4);
	
	for (int i = 0; i < 4; ++i)
	{
		rgb.emplace_back(dls(gen), dls(gen), dls(gen));
	}

	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		glClear(GL_COLOR_BUFFER_BIT);
		DrawRect(rgb);
		glfwSwapBuffers(window);
		glfwPollEvents();
	}
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
