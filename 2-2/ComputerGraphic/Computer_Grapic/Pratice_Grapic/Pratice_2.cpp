#include "general.h"
#include <random>
#include <vector>

using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> dls(0.0f, 1.0f);

bool reset = false;

struct RGB
{
	float r, g, b;
};

struct RECT
{
	bool active = false;
	bool selected = false;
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
			glColor3f(rect.color.r, rect.color.g, rect.color.b);
			glRectf(left, bottom, left + rect.width, bottom + rect.height);

			if (rect.selected)
			{
				glColor3f(0.0f, 0.0f, 1.0f);
				glLineWidth(3.0f);
				glBegin(GL_LINE_LOOP);
				glVertex2f(left, bottom);
				glVertex2f(left + rect.width, bottom);
				glVertex2f(left + rect.width, bottom + rect.height);
				glVertex2f(left, bottom + rect.height);
				glEnd();
				glLineWidth(1.0f);
			}
		}
	}
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		double x, y;
		int windowWidth, windowHeight;

		glfwGetWindowSize(window, &windowWidth, &windowHeight);
		glfwGetCursorPos(window, &x, &y);

		// window 좌표계에서 gl좌표계로 변환
		double mouseX = static_cast<double>(x / windowWidth * 2.0 - 1.0); 
		double mouseY = static_cast<double>(1.0 - y / windowHeight * 2.0);

		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 5; ++j)
			{
				rects[i][j].selected = false;
			}
		}

		for (int i = 3; i >= 0; --i)
		{
			for (int j = 4; j >= 0; --j)
			{
				auto& rect = rects[i][j];
				if (!rect.active) continue;

				bool clicked =
					mouseX >= rect.centerX - rect.width / 2.0f &&
					mouseX <= rect.centerX + rect.width / 2.0f &&
					mouseY >= rect.centerY - rect.height / 2.0f &&
					mouseY <= rect.centerY + rect.height / 2.0f;

				if (clicked)
				{
					rect.selected = true;
					return;
				}
			}
		}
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
				uniform_real_distribution<float> rectSize(0.1f, 0.4f);

				rect.width = rectSize(gen);
				rect.height = rectSize(gen);

				float width = rect.width / 2.0f;
				float height = rect.height / 2.0f;

				switch (key)
				{
				case GLFW_KEY_1: 
				{
					uniform_real_distribution<float> posX(-1.0f + width, -width);
					uniform_real_distribution<float> posY(height, 1.0f - height);
					rect.centerX = posX(gen);
					rect.centerY = posY(gen);
					rect.color = { dls(gen), dls(gen), dls(gen) };
					break;
				}
				case GLFW_KEY_2: 
				{
					uniform_real_distribution<float> posX(width, 1.0f - width);
					uniform_real_distribution<float> posY(height, 1.0f - height);
					rect.centerX = posX(gen);
					rect.centerY = posY(gen);
					rect.color = { dls(gen), dls(gen), dls(gen) };
					break;
				}
				case GLFW_KEY_3: 
				{
					uniform_real_distribution<float> posX(-1.0f + width, -width);
					uniform_real_distribution<float> posY(-1.0f + height, -height);
					rect.centerX = posX(gen);
					rect.centerY = posY(gen);
					rect.color = { dls(gen), dls(gen), dls(gen) };
					break;
				}
				case GLFW_KEY_4: 
				{
					uniform_real_distribution<float> posX(width, 1.0f - width);
					uniform_real_distribution<float> posY(-1.0f + height, -height);
					rect.centerX = posX(gen);
					rect.centerY = posY(gen);
					rect.color = { dls(gen), dls(gen), dls(gen) };
					break;
				}
				}
				rect.active = true;
				break;
			}
		}
	}
	else if (key == GLFW_KEY_EQUAL)
	{
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 5; ++j)
			{
				auto& rect = rects[i][j];

				if (rect.selected)
				{
					float newWidth = rect.width + 0.1f;
					float newHeight = rect.height + 0.1f;
					float left = rect.centerX - newWidth / 2.0f;
					float right = rect.centerX + newWidth / 2.0f;
					float bottom = rect.centerY - newHeight / 2.0f;
					float top = rect.centerY + newHeight / 2.0f;

					float areaLeft{};
					float areaRight{};
					float areaBottom{};
					float areaTop{};

					if (i == 0)
					{
						areaLeft = -1.0f;
						areaRight = 0.0f;
						areaBottom = 0.0f;
						areaTop = 1.0f;
					}
					else if (i == 1)
					{
						areaLeft = 0.0f;
						areaRight = 1.0f;
						areaBottom = 0.0f;
						areaTop = 1.0f;
					}
					else if (i == 2)
					{
						areaLeft = -1.0f;
						areaRight = 0.0f;
						areaBottom = -1.0f;
						areaTop = 0.0f;
					}
					else if (i == 3)
					{
						areaLeft = 0.0f;
						areaRight = 1.0f;
						areaBottom = -1.0f;
						areaTop = 0.0f;
					}

					if (left >= areaLeft && right <= areaRight &&
						bottom >= areaBottom && top <= areaTop)
					{
						rect.width = newWidth;
						rect.height = newHeight;
					}
					return;
				}
			}
		}
	}
	else if (key == GLFW_KEY_MINUS)
	{
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 5; ++j)
			{
				auto& rect = rects[i][j];

				if (rect.selected)
				{
					float newWidth = rect.width - 0.1f;
					float newHeight = rect.height - 0.1f;

					if (newWidth >= 0.1f && newHeight >= 0.1f)
					{
						rect.width = newWidth;
						rect.height = newHeight;
					}
				}
			}
		}
	}
	else if (key == GLFW_KEY_C)
	{
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 5; ++j)
			{
				auto& rect = rects[i][j];

				if (rect.selected)
				{
					rect.color = { dls(gen), dls(gen), dls(gen) };
				}
			}
		}
	}
	else if (key == GLFW_KEY_R)
	{
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 5; ++j)
			{
				rects[i][j] = {};
			}
		}

		reset = true;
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

		if (reset)
		{
			rgb.clear();
			for (int i = 0; i < 4; ++i)
			{
				rgb.emplace_back(dls(gen), dls(gen), dls(gen));
			}
			reset = false;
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
