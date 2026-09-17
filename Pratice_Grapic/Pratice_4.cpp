#include "general.h"
#include <random>

using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> color(0.0f, 1.0f);
uniform_int_distribution<int> dirt(0, 1);

const int windowWidth = 1200;
const int windowHeight = 1000;
const int maxRt = 5;
const float originWidth = 0.1f;
const float originHeight = 0.1f;;
const float descentDistance = 0.2f;
static bool startAnimation[5] = { false };
static bool inputMouse = true;

enum Direct
{
	UP_RIGHT,
	DOWN_RIGHT,
	UP_LEFT,
	DOWN_LEFT
};

enum RectDir
{
	UP,
	RIGHT,
	DOWN,
	LEFT
};

struct RGB
{
	float r, g, b;
};

struct RECT
{
	float centerX, centerY;
	float width;
	float height;
	float zooming = 0.05f;
	float rowDirection = 1.0f;
	float colDirection = 1.0f;
	float saveVom;
	bool active = false;
	bool descent = false;
	RGB rgb{};
	Direct dir;
	RectDir rDir = UP;
};

static RECT rects[maxRt]{};
static float originPosX[maxRt]{};
static float originPosY[maxRt]{};
static float elapsedTime{};
static float moveRt{};
static int idx{};


void ConvertMouse(GLFWwindow* window, double& mx, double& my)
{
	mx = mx / windowWidth * 2.0 - 1.0;
	my = 1.0 - my / windowHeight * 2.0;
}

float ColorChange()
{
	uniform_real_distribution<float> color(0.0f, 1.0f);

	return color(gen);
}

void InitRect(double& mx, double& my)
{
	int nidx = idx + 1;

	if (nidx <= maxRt)
	{
		mx = static_cast<float>(mx);
		my = static_cast<float>(my);

		rects[idx].centerX = mx;
		rects[idx].centerY = my;

		rects[idx].rgb = { color(gen), color(gen), color(gen) };
		rects[idx].width = originWidth;
		rects[idx].height = originHeight;
		rects[idx].active = true;
		rects[idx].dir = (dirt(gen) == 0) ? UP_RIGHT : DOWN_RIGHT;

		originPosX[idx] = rects[idx].centerX;
		originPosY[idx] = rects[idx].centerY;

		++idx;
	}
	else
	{
		inputMouse = false;
		cerr << "갯수 초과" << endl;
		return;
	}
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

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (inputMouse)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			double mx, my;
			glfwGetCursorPos(window, &mx, &my);

			ConvertMouse(window, mx, my);
			InitRect(mx, my);
		}
	}
}

void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	inputMouse = false;

	if (key == GLFW_KEY_1)
	{
		startAnimation[0] = !startAnimation[0];
		startAnimation[1] = false;
		startAnimation[2] = false;
	}
	else if (key == GLFW_KEY_2)
	{
		startAnimation[1] = !startAnimation[1];
		startAnimation[0] = false;
		startAnimation[2] = false;
	}
	else if (key == GLFW_KEY_3)
	{
		startAnimation[2] = !startAnimation[2];
		startAnimation[1] = false;
		startAnimation[0] = false;
	}
	else if (key == GLFW_KEY_4)
	{
		startAnimation[3] = !startAnimation[3];
	}
	else if (key == GLFW_KEY_5)
	{
		startAnimation[4] = !startAnimation[4];
	}
	else if (key == GLFW_KEY_S)
	{
		for (int i = 0; i < 5; ++i)
		{
			startAnimation[i] = false;
		}
	}
	else if (key == GLFW_KEY_M)
	{
		for (int i = 0; i < idx; ++i)
		{
			rects[i].centerX = originPosX[i];
			rects[i].centerY = originPosY[i];
		}

		for (int i = 0; i < 5; ++i)
		{
			startAnimation[i] = false;
		}
	}
	else if (key == GLFW_KEY_R)
	{
		for (int i = 0; i < maxRt; ++i)
		{
			rects[i] = {};
			startAnimation[i] = false;
			inputMouse = true;
		}
		idx = 0;
	}
}

bool ColideRect(const RECT& rect)
{
	bool hitLeft = rect.centerX - rect.width <= -1.0f;
	bool hitRight = rect.centerX + rect.width >= 1.0f;
	bool hitTop = rect.centerY + rect.height >= 1.0f;
	bool hitBottom = rect.centerY - rect.height <= -1.0f;

	return hitLeft || hitRight || hitTop || hitBottom;
}

void MoveRect(int i, float deltaTime)
{
	const float speed = 0.5f;
	// 1번
	if (i == 0)
	{
		float movement = speed * deltaTime;
		for (int rectIndex = 0; rectIndex < idx; ++rectIndex)
		{
			RECT& rect = rects[rectIndex];

			if (!rect.active) continue;

			if (rect.dir == UP_RIGHT || rect.dir == DOWN_RIGHT)
				rect.centerX += movement;
			else
				rect.centerX -= movement;

			if (rect.dir == UP_RIGHT || rect.dir == UP_LEFT)
				rect.centerY += movement;

			else
				rect.centerY -= movement;

			if (ColideRect(rect))
			{
				bool hitLeft = rect.centerX - rect.width <= -1.0f;
				bool hitRight = rect.centerX + rect.width >= 1.0f;
				bool hitTop = rect.centerY + rect.height >= 1.0f;
				bool hitBottom = rect.centerY - rect.height <= -1.0f;

				if (hitLeft) rect.centerX = -1.0f + rect.width;
				else if (hitRight) rect.centerX = 1.0f - rect.width;

				if (hitTop) rect.centerY = 1.0f - rect.height;
				else if (hitBottom) rect.centerY = -1.0f + rect.height;

				if (hitLeft || hitRight)
				{
					switch (rect.dir)
					{
					case UP_RIGHT: rect.dir = UP_LEFT; break;
					case DOWN_RIGHT: rect.dir = DOWN_LEFT; break;
					case UP_LEFT: rect.dir = UP_RIGHT; break;
					case DOWN_LEFT: rect.dir = DOWN_RIGHT; break;
					}
				}

				if (hitTop || hitBottom)
				{
					switch (rect.dir)
					{
					case UP_RIGHT: rect.dir = DOWN_RIGHT; break;
					case DOWN_RIGHT: rect.dir = UP_RIGHT; break;
					case UP_LEFT: rect.dir = DOWN_LEFT; break;
					case DOWN_LEFT: rect.dir = UP_LEFT; break;
					}
				}
			}
		}
	}
	//2번
	if (i == 1)
	{
		for (int i = 0; i < idx; ++i)
		{
			RECT rect = rects[i];

			if (!rect.active)	return;

			if (rect.descent)
			{
				float move = 0.08f * deltaTime;
				float remainingDistance = descentDistance - rect.saveVom;
				cerr << remainingDistance << endl;
				if (move >= remainingDistance)
				{
					move = remainingDistance;
					rect.descent = false;
				}

				rect.centerY -= move * rect.rowDirection;
				rect.saveVom += move;
			}
			else
			{
				moveRt = speed * deltaTime * rect.colDirection;

				rect.centerX += moveRt;

				float nextRight = rect.centerX + rect.width;
				float nextLeft = rect.centerX - rect.width;

				if (nextRight >= 1.0f)
				{
					rect.centerX = 1.0f - rect.width;
					rect.colDirection *= -1;
					rect.descent = true;
					rect.saveVom = 0.0f;
				}
				else if (nextLeft <= -1.0f)
				{
					rect.centerX = -1.0f + rect.width;
					rect.descent = true;
					rect.colDirection *= -1;
					rect.saveVom = 0.0f;
				}
			}

			rects[i] = rect;
		}
	}
	//3번
	if (i == 2)
	{
		for (int i = 0; i < idx; ++i)
		{
			RECT rt = rects[i];

			if (!rt.active) continue;

			float move = speed * deltaTime;
			if (rt.rDir == UP)
			{
				rt.centerY += move;

				if (rt.centerY + rt.height >= 1.0f)
				{
					rt.rDir = RIGHT;
				}
			}
			else if (rt.rDir == RIGHT)
			{
				rt.centerX += move;
				if (rt.centerX + rt.width >= 1.0f)
				{
					rt.rDir = DOWN;
				}
			}
			else if (rt.rDir == DOWN)
			{
				rt.centerY -= move;
				if (rt.centerY - rt.height <= -1.0f)
				{
					rt.rDir = LEFT;
				}
			}
			else if (rt.rDir == LEFT)
			{
				rt.centerX -= move;
				if (rt.centerX - rt.width <= -1.0f)
				{
					rt.rDir = UP;
				}
			}

			rects[i] = rt;
		}
	}
	// 4번
	if (i == 3)
	{
		for (int i = 0; i < idx; ++i)
		{
			if (!rects[i].active) continue;

			float change = rects[i].zooming * deltaTime;
			float width = rects[i].width + change;
			float height = rects[i].height + change;

			if (width >= 0.2f || height >= 0.2f)
			{
				if (width > 0.2f) width = 0.2f;
				if (height > 0.2f) height = 0.2f;

				if (rects[i].zooming > 0)
					rects[i].zooming = -rects[i].zooming; // 커지는 중일 때만 반전
			}
			else if (width <= 0.1f || height <= 0.1f)
			{
				if (width < 0.1f) width = 0.1f;
				if (height < 0.1f) height = 0.1f;

				if (rects[i].zooming < 0)
					rects[i].zooming = -rects[i].zooming; // 줄어드는 중일 때만 반전
			}

			rects[i].width = width;
			rects[i].height = height;
		}
	}
	if (i == 4)
	{
		elapsedTime += deltaTime;
		if (elapsedTime > 1.0f)
		{
			for (int i = 0; i < idx; ++i)
			{
				rects[i].rgb = { ColorChange(), ColorChange(), ColorChange() };
			}
			elapsedTime = 0.0f;
		}
	}
}

void CorrectRectBounds()
{
	for (int i = 0; i < idx; ++i)
	{
		RECT& rect = rects[i];
		if (!rect.active) continue;

		if (rect.centerX - rect.width <= -1.0f)
		{
			rect.centerX = -1.0f + rect.width;
		}
		else if (rect.centerX + rect.width >= 1.0f)
		{
			rect.centerX = 1.0f - rect.width;
		}

		if (rect.centerY - rect.height <= -1.0f)
		{
			rect.centerY = -1.0f + rect.height;
			if (rect.rowDirection > 0.0f)
			{
				rect.rowDirection = -1.0f;
				rect.descent = false;
			}
		}
		else if (rect.centerY + rect.height >= 1.0f)
		{
			rect.centerY = 1.0f - rect.height;
			if (rect.rowDirection < 0.0f)
			{
				rect.rowDirection = 1.0f;
				rect.descent = false;
			}
		}
	}
}

void StartAnime(float deltaTime)
{
	for (int i = 0; i < 5; ++i)
	{
		if (startAnimation[i])
		{
			MoveRect(i, deltaTime);
		}
	}

	CorrectRectBounds();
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

	GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "OpenGL", nullptr, nullptr);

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
	glClearColor(0.4f, 0.4f, 0.4f, 1.0f); //RGB 흰색

	float previousTime = static_cast<float>(glfwGetTime());

	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		float currentTime = static_cast<float>(glfwGetTime());
		float deltaTime = currentTime - previousTime;

		previousTime = currentTime;

		StartAnime(deltaTime);

		glClear(GL_COLOR_BUFFER_BIT);

		DrawRect();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
