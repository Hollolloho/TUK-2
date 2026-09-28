#include "general.h"
#include <algorithm>
#include <random>
#include <vector>

using namespace std;

const int windowWidth = 1200;
const int windowHeight = 800;
const int maxRt = 10;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> cor(0.0f, 1.0f);
uniform_real_distribution<float> pos(-0.8f, 0.8f);
uniform_real_distribution<float> rtSize(0.1f, 0.4f);
uniform_int_distribution<int> cnt(5, 10);
uniform_int_distribution<int> num(1, 4);

struct RGB
{
	float r, g, b;
};

struct Direction
{
	int dir;
	int dirX;
	int dirY;
};

struct RECT
{
	float centerX, centerY;
	float width, height;
	bool active = false;
	bool click = false;
	Direction direct;
	RGB color;
};

vector<RECT> rects;
vector<RECT> splitRects;
int idx{};

void InitRect();
void DrawRect();
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void ConvertWindowPos(double& mx, double& my);
void StartAnime(float deltaTime);
void MoveRect(RECT& rt);
void CorrectPosition(RECT& rt, int fixX, int fixY);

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

		glClear(GL_COLOR_BUFFER_BIT);

		StartAnime(deltaTime);
		DrawRect();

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
		rt.direct.dir = num(gen);

		++idx;

		rects.push_back(rt);
	}
}

void DrawRect()
{
	for (const auto& i : rects)
	{
		if (!i.active) continue;

		float rtLeft = i.centerX - i.width;
		float rtRight = i.centerX + i.width;
		float rtTop = i.centerY + i.height;
		float rtBottom = i.centerY - i.height;

		glColor3f(i.color.r, i.color.g, i.color.b);
		glRectf(rtLeft, rtBottom, rtRight, rtTop);
	}

	for (const auto& i : splitRects)
	{
		if (!i.active) continue;

		float rtLeft = i.centerX - i.width;
		float rtRight = i.centerX + i.width;
		float rtTop = i.centerY + i.height;
		float rtBottom = i.centerY - i.height;

		glColor3f(i.color.r, i.color.g, i.color.b);
		glRectf(rtLeft, rtBottom, rtRight, rtTop);
	}
}

void ConvertWindowPos(double& mx, double& my)
{
	mx = static_cast<float>(mx / windowWidth * 2.0 - 1.0);
	my = static_cast<float>(1.0 - my / windowHeight * 2.0);
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	if (action != GLFW_PRESS) return;

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		double mx, my;
		glfwGetCursorPos(window, &mx, &my);
		ConvertWindowPos(mx, my);

		for (auto& i : rects)
		{
			float rtLeft = i.centerX - i.width;
			float rtRight = i.centerX + i.width;
			float rtTop = i.centerY + i.height;
			float rtBottom = i.centerY - i.height;

			bool check = rtLeft <= mx && mx <= rtRight && rtBottom <= my && my <= rtTop;
			if (check)
			{
				i.click = true;
			}
		}
	}
}

void StartAnime(float deltaTime)
{
	for (auto& i : rects)
	{
		if (i.click && i.active)
		{
			MoveRect(i);
		}
	}

	const float moveSpeed = 0.3f;
	const float shrinkSpeed = 0.05f;

	for (auto& i : splitRects)
	{
		if (!i.active) continue;

		i.centerX += i.direct.dirX * moveSpeed * deltaTime;
		i.centerY += i.direct.dirY * moveSpeed * deltaTime;
		i.width -= shrinkSpeed * deltaTime;
		i.height -= shrinkSpeed * deltaTime;

		if (i.width <= 0.005f || i.height <= 0.005f)
		{
			i.active = false;
		}
	}

	// active만 false로 바꾸면 벡터 안에는 사각형이 계속 남는다.
	// 애니메이션이 끝난 사각형을 실제로 지워 다음 분할 때 메모리를 재사용한다.
	std::erase_if(splitRects, [](const RECT& rt) {return !rt.active;});
}

void CorrectPosition(RECT& rt, int fixX, int fixY)
{
	// 자식은 처음에 2x2 격자 위치에서 만들어진다.
	// fixX/fixY만큼 보정해서 좌, 우, 상, 하 축 위에 정확히 올린다.
	// 예: 오른쪽 위 조각 (+width, +height)은 위로 이동하므로
	//     x를 -width 보정해 (0, +height)에서 출발시킨다.
	rt.centerX += fixX * rt.width;
	rt.centerY += fixY * rt.height;
}

void MoveRect(RECT& rt)
{
	rt.active = false;
	rt.click = false;
	float childWidth = rt.width / 2.0f;
	float childHeight = rt.height / 2.0f;

	int posX[4] = { -1, 1, -1, 1 };
	int posY[4] = { 1, 1, -1, -1 };

	int moveX[4] = { -1, 0, 0, 1 };
	int moveY[4] = { 0, 1, -1, 0 };

	int fixX[4] = { 0, -1, 1, 0 };
	int fixY[4] = { -1, 0, 0, 1 };

	if (rt.direct.dir == 1) // 좌우상하 이동
	{
		for (int i = 0; i < 4; ++i)
		{
			RECT splitRect = rt;
			splitRect.active = true;
			splitRect.click = false;

			splitRect.width = childWidth;
			splitRect.height = childHeight;

			splitRect.centerX = rt.centerX + posX[i] * childWidth;
			splitRect.centerY = rt.centerY + posY[i] * childHeight;
			splitRect.direct.dirX = moveX[i];
			splitRect.direct.dirY = moveY[i];
			//CorrectPosition(splitRect, fixX[i], fixY[i]);
			splitRects.push_back(splitRect);
		}
	}
	else if (rt.direct.dir == 2) // 대각선 이동
	{
		for (int i = 0; i < 4; ++i)
		{
			RECT splitRect = rt;
			splitRect.active = true;
			splitRect.click = false;

			splitRect.width = childWidth;
			splitRect.height = childHeight;

			splitRect.centerX = rt.centerX + posX[i] * childWidth;
			splitRect.centerY = rt.centerY + posY[i] * childHeight;

			int xDir = (i % 2 == 0) ? -1 : 1;
			int yDir = (i < 2) ? 1 : -1;
		
			splitRect.direct.dirX = xDir;
			splitRect.direct.dirY = yDir;
			splitRects.push_back(splitRect);
		}

	}
	else if (rt.direct.dir == 3) // 사등분 된 사각형이 한쪽 방향으로 같이 이동
	{
		int dir = num(gen);
		
		for (int i = 0; i < 4; ++i)
		{
			RECT splitRect = rt;
			splitRect.active = true;
			splitRect.click = false;

			splitRect.width = childWidth;
			splitRect.height = childHeight;

			splitRect.centerX = rt.centerX + posX[i] * childWidth;
			splitRect.centerY = rt.centerY + posY[i] * childHeight;

			splitRect.direct.dirX = moveX[dir-1];
			splitRect.direct.dirY = moveY[dir-1];
			splitRects.push_back(splitRect);
		}
	}
	else if (rt.direct.dir == 4)	// 좌우상하와 대각선 이동
	{
		for (int i = 0; i < 8; ++i)
		{
			RECT splitRect = rt;
			splitRect.active = true;
			splitRect.click = false;

			splitRect.width = childWidth;
			splitRect.height = childHeight;

			if (i < 4)
			{
				splitRect.centerX = rt.centerX + posX[i] * childWidth;
				splitRect.centerY = rt.centerY + posY[i] * childHeight;
				splitRect.direct.dirX = moveX[i];
				splitRect.direct.dirY = moveY[i];
				CorrectPosition(splitRect, fixX[i], fixY[i]);
			}
			else
			{
				int key = i - 4;
				splitRect.centerX = rt.centerX + posX[key] * childWidth;
				splitRect.centerY = rt.centerY + posY[key] * childHeight;
				int xDir = (key % 2 == 0) ? -1 : 1;
				int yDir = (key < 2) ? 1 : -1;
				splitRect.direct.dirX = xDir;
				splitRect.direct.dirY = yDir;
			}
			splitRects.push_back(splitRect);
		}
	}
}
