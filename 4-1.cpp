#include "3-2.h"
#include "resource.h"
using namespace std;

const int diagramNum = 4;
const int margin = 50;
const int orbitSize = 15;
const int moving = 15;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution uid(0, 1);

void SetDiagram(Diagram& d, int left, int top, int size, int shape) {
	d.left = left + margin;
	d.top = top + margin;
	d.right = left + size - margin;
	d.bottom = top + size - margin;
	d.shape = shape;
	d.selectShape = false;
}

void MoveDiagram(Diagram& d, int xCenter, int yCenter, int size, int shape) {
	int half = size / 3;
	d.left = xCenter - half;
	d.top = yCenter - half;
	d.right = xCenter + half;
	d.bottom = yCenter + half;
	d.shape = shape;
}

void SetSelectDiagram(Diagram& sel, const Diagram& back, int padding, int shape) {
	sel.left = back.left - padding;
	sel.top = back.top - padding;
	sel.right = back.right + padding;
	sel.bottom = back.bottom + padding;
	sel.shape = shape;
	sel.selectShape = false;
}

// 추가: 방향 flag 초기화
void ClearDirect(Orbit& orbit) {
	orbit.direct.right = false;
	orbit.direct.down = false;
	orbit.direct.left = false;
	orbit.direct.up = false;
	orbit.direct.crossDown = false;
	orbit.direct.crossUp = false;
}

void InitOrbit(Orbit& orbit, const Diagram& backGround) {
	orbit.orbitCenterX = (backGround.left + backGround.right) / 2;
	orbit.orbitCenterY = (backGround.top + backGround.bottom) / 2;
	orbit.radius = (backGround.right - backGround.left) / 2;
	orbit.shape = 1;
	orbit.centerX = orbit.orbitCenterX + orbit.radius;
	orbit.centerY = orbit.orbitCenterY;
	orbit.spinOrbit = uid(gen);
	orbit.color = RGB(178, 204, 255);

	ClearDirect(orbit);

	if (orbit.spinOrbit == 0) {
		orbit.direct.right = true;
	}
	else {
		orbit.direct.down = true;
	}
}

void ResetOrbit(Orbit& orbit, const Diagram& backGround) {
	orbit.orbitCenterX = (backGround.left + backGround.right) / 2;
	orbit.orbitCenterY = (backGround.top + backGround.bottom) / 2;
	orbit.radius = (backGround.right - backGround.left) / 2;

	// 공전 도형 모양은 유지
	// orbit.shape = 1;  // 이 줄은 빼는 게 맞음

	ClearDirect(orbit);

	// 원
	if (backGround.shape == 1) {
		orbit.centerX = orbit.orbitCenterX + orbit.radius;
		orbit.centerY = orbit.orbitCenterY;

		if (orbit.spinOrbit == 0) {
			orbit.direct.right = true;
		}
		else {
			orbit.direct.down = true;
		}
	}
	// 사각형
	else if (backGround.shape == 2) {
		orbit.centerX = backGround.left;
		orbit.centerY = backGround.top;

		if (orbit.spinOrbit == 0) {
			orbit.direct.down = true;
		}
		else {
			orbit.direct.right = true;
		}
	}
	// 삼각형
	else if (backGround.shape == 3) {
		orbit.centerX = (backGround.left + backGround.right) / 2;
		orbit.centerY = backGround.top;
		orbit.direct.crossDown = true;
	}
}

void SpinOrbit(Orbit& orbit, const Diagram& backDiagram) {
	int moveX;
	int moveY;

	if (orbit.direct.right) {
		moveX = orbit.centerX + moving;
		if (moveX < backDiagram.right) {
			orbit.centerX = moveX;
		}
		else {
			orbit.centerX = backDiagram.right;
			orbit.direct.right = false;
			orbit.direct.down = true;
		}
	}
	else if (orbit.direct.down) {
		moveY = orbit.centerY + moving;
		if (moveY < backDiagram.bottom) {
			orbit.centerY = moveY;
		}
		else {
			orbit.centerY = backDiagram.bottom;
			orbit.direct.down = false;
			orbit.direct.left = true;
		}
	}
	else if (orbit.direct.left) {
		moveX = orbit.centerX - moving;
		if (moveX > backDiagram.left) {
			orbit.centerX = moveX;
		}
		else {
			orbit.centerX = backDiagram.left;
			orbit.direct.left = false;
			orbit.direct.up = true;
		}
	}
	else if (orbit.direct.up) {
		moveY = orbit.centerY - moving;
		if (moveY > backDiagram.top) {
			orbit.centerY = moveY;
		}
		else {
			orbit.centerY = backDiagram.top;
			orbit.direct.up = false;
			orbit.direct.right = true;
		}
	}
}

void SpinReverseOrbit(Orbit& orbit, const Diagram& backDiagram) {
	int moveX;
	int moveY;

	if (orbit.direct.down) {
		moveY = orbit.centerY + moving;
		if (moveY < backDiagram.bottom) {
			orbit.centerY = moveY;
		}
		else {
			orbit.centerY = backDiagram.bottom;
			orbit.direct.down = false;
			orbit.direct.right = true;
		}
	}
	else if (orbit.direct.right) {
		moveX = orbit.centerX + moving;
		if (moveX < backDiagram.right) {
			orbit.centerX = moveX;
		}
		else {
			orbit.centerX = backDiagram.right;
			orbit.direct.right = false;
			orbit.direct.up = true;
		}
	}
	else if (orbit.direct.up) {
		moveY = orbit.centerY - moving;
		if (moveY > backDiagram.top) {
			orbit.centerY = moveY;
		}
		else {
			orbit.centerY = backDiagram.top;
			orbit.direct.up = false;
			orbit.direct.left = true;
		}
	}
	else if (orbit.direct.left) {
		moveX = orbit.centerX - moving;
		if (moveX > backDiagram.left) {
			orbit.centerX = moveX;
		}
		else {
			orbit.centerX = backDiagram.left;
			orbit.direct.left = false;
			orbit.direct.down = true;
		}
	}
}

void TriangleSpin(Orbit& orbit, const Diagram back) {
	int center = (back.left + back.right) / 2;
	int halfWidth = (back.right - back.left) / 2;
	int height = back.bottom - back.top;

	if (orbit.spinOrbit == 0) {
		if (orbit.direct.crossDown) {
			int nextY = orbit.centerY + moving;

			if (nextY < back.bottom) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.bottom;
			}

			orbit.centerX = center - ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY >= back.bottom) {
				orbit.centerX = back.left;
				orbit.centerY = back.bottom;
				orbit.direct.crossDown = false;
				orbit.direct.right = true;
			}
		}
		else if (orbit.direct.right) {
			int nextX = orbit.centerX + moving;

			if (nextX < back.right) {
				orbit.centerX = nextX;
			}
			else {
				orbit.centerX = back.right;
				orbit.direct.right = false;
				orbit.direct.crossUp = true;
			}

			orbit.centerY = back.bottom;
		}
		else if (orbit.direct.crossUp) {
			int nextY = orbit.centerY - moving;

			if (nextY > back.top) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.top;
			}

			orbit.centerX = center + ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY <= back.top) {
				orbit.centerX = center;
				orbit.centerY = back.top;
				orbit.direct.crossUp = false;
				orbit.direct.crossDown = true;
			}
		}
	}
	else if (orbit.spinOrbit == 1) {
		if (orbit.direct.crossDown) {
			int nextY = orbit.centerY + moving;

			if (nextY < back.bottom) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.bottom;
			}

			orbit.centerX = center + ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY >= back.bottom) {
				orbit.centerX = back.right;
				orbit.centerY = back.bottom;
				orbit.direct.crossDown = false;
				orbit.direct.left = true;
			}
		}
		else if (orbit.direct.left) {
			int nextX = orbit.centerX - moving;

			if (nextX > back.left) {
				orbit.centerX = nextX;
			}
			else {
				orbit.centerX = back.left;
				orbit.direct.left = false;
				orbit.direct.crossUp = true;
			}

			orbit.centerY = back.bottom;
		}
		else if (orbit.direct.crossUp) {
			int nextY = orbit.centerY - moving;

			if (nextY > back.top) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.top;
			}

			orbit.centerX = center - ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY <= back.top) {
				orbit.centerX = center;
				orbit.centerY = back.top;
				orbit.direct.crossUp = false;
				orbit.direct.crossDown = true;
			}
		}
	}
}

void UpdateOrbit(Orbit& orbit, double theta) {
	orbit.centerX = orbit.orbitCenterX + (int)(orbit.radius * cos(theta));
	orbit.centerY = orbit.orbitCenterY - (int)(orbit.radius * sin(theta));
}

int CheckShape(const Diagram d) {
	if (d.shape == 1) return 1;
	else if (d.shape == 2) return 2;
	else return 3;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow) {
	HWND hWnd;
	MSG Message;
	WNDCLASSEX WndClass = {};

	g_hInst = hInstance;

	WndClass.cbSize = sizeof(WndClass);
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	WndClass.lpfnWndProc = WndProc;
	WndClass.cbClsExtra = 0;
	WndClass.cbWndExtra = 0;
	WndClass.hInstance = hInstance;
	WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	WndClass.lpszMenuName = MAKEINTRESOURCE(IDR_MENU1);
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

	RegisterClassEx(&WndClass);

	hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		100, 100, 800, 800,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	HBRUSH hBrush, oldBrush;
	HPEN hPen, oldPen;
	static Diagram backDiagram[diagramNum]{};
	static Diagram selectDia[diagramNum]{};
	static Orbit orbit[diagramNum]{};
	RECT rt;

	static double theta[diagramNum]{};
	static int checkNum[diagramNum]{};
	static int state[diagramNum];
	static int diagramSize;
	static int speed = 30;
	static int mx;
	static int my;
	static int currentROP2;
	static bool push_c = true;
	static bool reversalKey[diagramNum]{ false };

	switch (msg) {
	case WM_CREATE: {
		GetClientRect(hWnd, &rt);

		int cWidth = rt.right - rt.left;
		int cHeight = rt.bottom - rt.top;

		diagramSize = min((cWidth - margin * 3) / 2, (cHeight - margin * 3) / 2);

		SetDiagram(backDiagram[0], margin, margin, diagramSize, 1);
		SetDiagram(backDiagram[1], margin * 2 + diagramSize, margin, diagramSize, 1);
		SetDiagram(backDiagram[2], margin, margin * 2 + diagramSize, diagramSize, 1);
		SetDiagram(backDiagram[3], margin * 2 + diagramSize, margin * 2 + diagramSize, diagramSize, 1);

		for (int i = 0; i < diagramNum; ++i) {
			InitOrbit(orbit[i], backDiagram[i]);
		}
		break;
	}
	case WM_CHAR:
	{
		switch (wParam) {
		case 'c':
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					// 현재 삼각형 방향 상태 저장
					bool wasCrossDown = orbit[i].direct.crossDown;
					bool wasCrossUp = orbit[i].direct.crossUp;

					if (orbit[i].spinOrbit == 0) {
						orbit[i].spinOrbit = 1;

						if (backDiagram[i].shape == 2) {
							ClearDirect(orbit[i]);

							if (orbit[i].centerX == backDiagram[i].left && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.up = true;
							}
							else if (orbit[i].centerX < backDiagram[i].right && orbit[i].centerY == backDiagram[i].top) {
								orbit[i].direct.right = true;
							}
							else if (orbit[i].centerX == backDiagram[i].right && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.down = true;
							}
							else if (orbit[i].centerX >= backDiagram[i].left && orbit[i].centerY >= backDiagram[i].bottom) {
								orbit[i].direct.left = true;
							}
						}
						else if (backDiagram[i].shape == 3) {
							ClearDirect(orbit[i]);

							if (wasCrossDown) {
								orbit[i].direct.crossUp = true;
							}
							else if (wasCrossUp) {
								orbit[i].direct.crossDown = true;
							}
							else {
								orbit[i].direct.left = true;
							}
						}
					}
					else {
						orbit[i].spinOrbit = 0;

						if (backDiagram[i].shape == 2) {
							ClearDirect(orbit[i]);

							if (orbit[i].centerX == backDiagram[i].left && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.up = true;
							}
							else if (orbit[i].centerX < backDiagram[i].right && orbit[i].centerY == backDiagram[i].top) {
								orbit[i].direct.right = true;
							}
							else if (orbit[i].centerX == backDiagram[i].right && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.down = true;
							}
							else if (orbit[i].centerX >= backDiagram[i].left && orbit[i].centerY >= backDiagram[i].bottom) {
								orbit[i].direct.left = true;
							}
						}
						else if (backDiagram[i].shape == 3) {
							ClearDirect(orbit[i]);

							if (wasCrossDown) {
								orbit[i].direct.crossUp = true;
							}
							else if (wasCrossUp) {
								orbit[i].direct.crossDown = true;
							}
							else {
								orbit[i].direct.left = true;
							}
						}
					}
					push_c = !push_c;
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'r':
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					backDiagram[i].shape = 2;

					orbit[i].centerX = backDiagram[i].left;
					orbit[i].centerY = backDiagram[i].top;

					ClearDirect(orbit[i]);

					if (orbit[i].spinOrbit == 0) {
						orbit[i].direct.down = true;
					}
					else {
						orbit[i].direct.right = true;
					}
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 't':
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					backDiagram[i].shape = 3;
					orbit[i].centerX = (backDiagram[i].left + backDiagram[i].right) / 2;
					orbit[i].centerY = backDiagram[i].top;

					orbit[i].direct.right = false;
					orbit[i].direct.down = false;
					orbit[i].direct.left = false;
					orbit[i].direct.up = false;
					orbit[i].direct.crossUp = false;
					orbit[i].direct.crossDown = true;

					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'm':
		{
			static bool push_m[diagramNum]{ false };

			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					if (!push_m[i]) {
						orbit[i].shape = 2;
						push_m[i] = true;
					}
					else {
						orbit[i].shape = 1;
						push_m[i] = false;
					}
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'q':
		{
			DestroyWindow(hWnd);
		}
		}
		break;
	}
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case ID_GAME_START:
		{
			SetTimer(hWnd, 1, speed, NULL);
			SetTimer(hWnd, 2, speed, NULL);
			SetTimer(hWnd, 3, speed, NULL);
			SetTimer(hWnd, 4, speed, NULL);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case ID_GAME_STOP:
		{
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
			KillTimer(hWnd, 3);
			KillTimer(hWnd, 4);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case ID_GAME_QUIT:
		{
			DestroyWindow(hWnd);
			break;
		}
		case ID_SELECTION_1:
		{
			backDiagram[0].selectShape = true;
			for (int i = 1; i < diagramNum; ++i) {
				backDiagram[i].selectShape = false;
			}
			SetSelectDiagram(selectDia[0], backDiagram[0], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SELECTION_2:
		{
			backDiagram[1].selectShape = true;
			backDiagram[0].selectShape = false;
			backDiagram[2].selectShape = false;
			backDiagram[3].selectShape = false;
			SetSelectDiagram(selectDia[1], backDiagram[1], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SELECTION_3:
		{
			backDiagram[2].selectShape = true;
			backDiagram[0].selectShape = false;
			backDiagram[1].selectShape = false;
			backDiagram[3].selectShape = false;
			SetSelectDiagram(selectDia[2], backDiagram[2], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SELECTION_4:
		{
			backDiagram[3].selectShape = true;
			for (int i = 0; i < diagramNum - 1; ++i) {
				backDiagram[i].selectShape = false;
			}
			SetSelectDiagram(selectDia[3], backDiagram[3], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SPEED_FAST:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					SetTimer(hWnd, i + 1, 10, NULL);
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SPEED_MEDIUM:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					SetTimer(hWnd, i + 1, 100, NULL);
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SPEED_SLOW:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					SetTimer(hWnd, i + 1, 1000, NULL);
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_COLOR_CYAN:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					orbit[i].color = RGB(0, 255, 255);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_COLOR_MAGENTA:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					orbit[i].color = RGB(255, 0, 255);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_COLOR_YELLOW:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					orbit[i].color = RGB(255, 255, 0);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SHAPE_CIRCLE:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape)
				{
					orbit[i].shape = 1;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SHAPE_RECTANGLE:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape)
				{
					orbit[i].shape = 2;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case ID_SHAPE_TRIANGLE:
		{
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape)
				{
					orbit[i].shape = 3;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		}
		break;
	}
	case WM_LBUTTONDOWN:
	{
		for (int i = 0; i < diagramNum; ++i) {
			if (backDiagram[i].selectShape) {
				if (speed <= 0 || speed <= 30) {
					speed += 5;
				}
				else {
					speed = 5;
				}
				SetTimer(hWnd, i + 1, speed, NULL);
				break;
			}
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_RBUTTONDOWN:
	{
		static Diagram save[diagramNum]{};
		static bool swap[diagramNum]{ false };

		mx = LOWORD(lParam) - margin;
		my = HIWORD(lParam) - margin;

		for (int i = 0; i < diagramNum; ++i) {
			if (backDiagram[i].selectShape) {
				if (!swap[i]) {
					save[i] = backDiagram[i];
					swap[i] = true;
					MoveDiagram(backDiagram[i], mx, my, diagramSize, backDiagram[i].shape);
					ResetOrbit(orbit[i], backDiagram[i]);
					SetSelectDiagram(selectDia[i], backDiagram[i], 20, 2);
				}
				else {
					backDiagram[i] = save[i];
					ResetOrbit(orbit[i], backDiagram[i]);
					SetSelectDiagram(selectDia[i], backDiagram[i], 20, 2);
					swap[i] = false;
				}
				break;
			}
		}

		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_RBUTTONDBLCLK:
	{
		for (int i = 0; i < diagramNum; ++i) {
			if (backDiagram[i].selectShape) {
				reversalKey[i] = !reversalKey[i];
			}
		}

		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_TIMER: {
		if (wParam == 1) {
			checkNum[0] = CheckShape(backDiagram[0]);
			if (checkNum[0] == 1) {
				if (orbit[0].spinOrbit == 0) {
					theta[0] += 0.05;

					if (theta[0] >= 2 * 3.141592) {
						theta[0] -= 2 * 3.141592;
					}
				}
				else {
					theta[0] -= 0.05;
					if (theta[0] <= 0) {
						theta[0] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[0], theta[0]);
			}
			else if (checkNum[0] == 2) {
				if (orbit[0].spinOrbit == 0) {
					SpinReverseOrbit(orbit[0], backDiagram[0]);
				}
				else if (orbit[0].spinOrbit == 1) {
					SpinOrbit(orbit[0], backDiagram[0]);
				}
			}
			else if (checkNum[0] == 3) {
				if (orbit[0].spinOrbit == 0) {
					TriangleSpin(orbit[0], backDiagram[0]);
				}
				else if (orbit[0].spinOrbit == 1) {
					TriangleSpin(orbit[0], backDiagram[0]);
				}
			}

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 2) {
			checkNum[1] = CheckShape(backDiagram[1]);
			if (checkNum[1] == 1) {
				if (orbit[1].spinOrbit == 0) {
					theta[1] += 0.03;

					if (theta[1] >= 2 * 3.141592) {
						theta[1] -= 2 * 3.141592;
					}
				}
				else {
					theta[1] -= 0.03;
					if (theta[1] <= 0) {
						theta[1] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[1], theta[1]);
			}
			else if (checkNum[1] == 2) {
				if (orbit[1].spinOrbit == 0) {
					SpinReverseOrbit(orbit[1], backDiagram[1]);
				}
				else if (orbit[1].spinOrbit == 1) {
					SpinOrbit(orbit[1], backDiagram[1]);
				}
			}
			else if (checkNum[1] == 3) {
				if (orbit[1].spinOrbit == 0) {
					TriangleSpin(orbit[1], backDiagram[1]);
				}
				else if (orbit[1].spinOrbit == 1) {
					TriangleSpin(orbit[1], backDiagram[1]);
				}
			}

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 3) {
			checkNum[2] = CheckShape(backDiagram[2]);
			if (checkNum[2] == 1) {
				if (orbit[2].spinOrbit == 0) {
					theta[2] += 0.07;

					if (theta[2] >= 2 * 3.141592) {
						theta[2] -= 2 * 3.141592;
					}
				}
				else {
					theta[2] -= 0.05;
					if (theta[2] <= 0) {
						theta[2] += 2 * 3.141592;
					}
				}

				UpdateOrbit(orbit[2], theta[2]);
			}
			else if (checkNum[2] == 2) {
				if (orbit[2].spinOrbit == 0) {
					SpinReverseOrbit(orbit[2], backDiagram[2]);
				}
				else if (orbit[2].spinOrbit == 1) {
					SpinOrbit(orbit[2], backDiagram[2]);
				}
			}
			else if (checkNum[2] == 3) {
				if (orbit[2].spinOrbit == 0) {
					TriangleSpin(orbit[2], backDiagram[2]);
				}
				else if (orbit[2].spinOrbit == 1) {
					TriangleSpin(orbit[2], backDiagram[2]);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 4) {
			checkNum[3] = CheckShape(backDiagram[3]);
			if (checkNum[3] == 1) {
				if (orbit[3].spinOrbit == 0) {
					theta[3] += 0.01;

					if (theta[3] >= 2 * 3.141592) {
						theta[3] -= 2 * 3.141592;
					}
				}
				else {
					theta[3] -= 0.01;
					if (theta[3] <= 0) {
						theta[3] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[3], theta[3]);
			}
			else if (checkNum[3] == 2) {
				if (orbit[3].spinOrbit == 0) {
					SpinReverseOrbit(orbit[3], backDiagram[3]);
				}
				else if (orbit[3].spinOrbit == 1) {
					SpinOrbit(orbit[3], backDiagram[3]);
				}
			}
			else if (checkNum[3] == 3) {
				if (orbit[3].spinOrbit == 0) {
					TriangleSpin(orbit[3], backDiagram[3]);
				}
				else if (orbit[3].spinOrbit == 1) {
					TriangleSpin(orbit[3], backDiagram[3]);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		for (int i = 0; i < diagramNum; ++i) {
			if (reversalKey[i]) {
				hPen = CreatePen(PS_SOLID, 3, RGB(235, 235, 235));
				oldPen = (HPEN)SelectObject(hDC, hPen);

				if (backDiagram[i].selectShape) {
					Rectangle(hDC, selectDia[i].left, selectDia[i].top,
						selectDia[i].right, selectDia[i].bottom);
				}

				int left = backDiagram[i].left;
				int top = backDiagram[i].top;
				int right = backDiagram[i].right;
				int bottom = backDiagram[i].bottom;

				if (backDiagram[i].shape == 2) {
					Rectangle(hDC, left, top, right, bottom);
				}
				else if (backDiagram[i].shape == 3) {
					POINT pt[3]{};
					int centerX = (right + left) / 2;
					pt[0] = { centerX, top };
					pt[1] = { left, bottom };
					pt[2] = { right, bottom };
					Polygon(hDC, pt, 3);
				}
				else {
					Ellipse(hDC, left, top, right, bottom);
				}

				int centerX = (right + left) / 2;
				int centerY = (bottom + top) / 2;
				HBRUSH centerBrush = CreateSolidBrush(RGB(255, 167, 167));
				HBRUSH oldBrush1 = (HBRUSH)SelectObject(hDC, centerBrush);

				Ellipse(hDC, centerX - orbitSize, centerY - orbitSize,
					centerX + orbitSize, centerY + orbitSize);
				SelectObject(hDC, oldBrush1);
				DeleteObject(centerBrush);

				HBRUSH orbitBrush = CreateSolidBrush(orbit[i].color);
				HBRUSH oldBrush3 = (HBRUSH)SelectObject(hDC, orbitBrush);
				if (orbit[i].shape == 1)
				{
					Ellipse(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else if (orbit[i].shape == 2)
				{
					Rectangle(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else if (orbit[i].shape == 3)
				{
					POINT pt[3];
					pt[0] = { orbit[i].centerX, orbit[i].centerY - orbitSize };
					pt[1] = { orbit[i].centerX - orbitSize, orbit[i].centerY + orbitSize };
					pt[2] = { orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize };

					Polygon(hDC, pt, 3);
				}

				SelectObject(hDC, oldBrush3);
				DeleteObject(orbitBrush);

				SelectObject(hDC, oldPen);
				DeleteObject(hPen);
			}

			else if (!reversalKey[i]) {
				hPen = CreatePen(PS_SOLID, 3, RGB(0, 0, 0));
				oldPen = (HPEN)SelectObject(hDC, hPen);

				if (backDiagram[i].selectShape) {
					Rectangle(hDC, selectDia[i].left, selectDia[i].top,
						selectDia[i].right, selectDia[i].bottom);
				}
				SelectObject(hDC, oldPen);
				DeleteObject(hPen);

				int left = backDiagram[i].left;
				int top = backDiagram[i].top;
				int right = backDiagram[i].right;
				int bottom = backDiagram[i].bottom;

				if (backDiagram[i].shape == 2) {
					Rectangle(hDC, left, top, right, bottom);
				}
				else if (backDiagram[i].shape == 3) {
					POINT pt[3]{};
					int centerX = (right + left) / 2;
					pt[0] = { centerX, top };
					pt[1] = { left, bottom };
					pt[2] = { right, bottom };
					Polygon(hDC, pt, 3);
				}
				else {
					Ellipse(hDC, left, top, right, bottom);
				}

				hBrush = CreateSolidBrush(RGB(255, 167, 167));
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int centerX = (right + left) / 2;
				int centerY = (bottom + top) / 2;
				Ellipse(hDC, centerX - orbitSize, centerY - orbitSize,
					centerX + orbitSize, centerY + orbitSize);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);

				hBrush = CreateSolidBrush(orbit[i].color);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);
				if (orbit[i].shape == 1)
				{
					Ellipse(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else if (orbit[i].shape == 2)
				{
					Rectangle(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else if (orbit[i].shape == 3)
				{
					POINT pt[3];
					pt[0] = { orbit[i].centerX, orbit[i].centerY - orbitSize };
					pt[1] = { orbit[i].centerX - orbitSize, orbit[i].centerY + orbitSize };
					pt[2] = { orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize };

					Polygon(hDC, pt, 3);
				}

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
		}
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		KillTimer(hWnd, 1);
		KillTimer(hWnd, 2);
		KillTimer(hWnd, 3);
		KillTimer(hWnd, 4);

		PostQuitMessage(0);
		return 0;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}