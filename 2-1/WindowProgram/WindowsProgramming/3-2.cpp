#include "3-2.h"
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
	d.left = xCenter - half;	// 70
	d.top = yCenter - half;
	d.right = xCenter + half;	// 130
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

void InitOrbit(Orbit& orbit, const Diagram& backGround) {
	orbit.orbitCenterX = (backGround.left + backGround.right) / 2;
	orbit.orbitCenterY = (backGround.top + backGround.bottom) / 2;
	orbit.radius = (backGround.right - backGround.left) / 2;
	orbit.shape = 1;
	orbit.centerX = orbit.orbitCenterX + orbit.radius;
	orbit.centerY = orbit.orbitCenterY;
	orbit.spinOrbit = uid(gen);
	if (orbit.spinOrbit == 0) {
		orbit.direct.right = true;  // [num] 제거
	}
	else {
		orbit.direct.down = true;   // [num] 제거
	}
}
void ResetOrbit(Orbit& orbit, const Diagram& backGround) {
	orbit.orbitCenterX = (backGround.left + backGround.right) / 2;
	orbit.orbitCenterY = (backGround.top + backGround.bottom) / 2;
	orbit.radius = (backGround.right - backGround.left) / 2;
	orbit.shape = 1;
	orbit.centerX = orbit.orbitCenterX + orbit.radius;
	orbit.centerY = orbit.orbitCenterY;
}

void SpinOrbit(Orbit& orbit, const Diagram& backDiagram) {
	int moveX;
	int moveY;
	// WM_TIMER 내부 사각형 이동 부분 (wParam == 1 기준, 나머지도 동일하게 [0] → direct)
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
	// WM_TIMER 내부 사각형 이동 부분 (wParam == 1 기준, 나머지도 동일하게 [0] → direct)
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

	if (orbit.spinOrbit == 0) {	// 반시계
		// 1. 꼭대기 -> 왼쪽 아래
		if (orbit.direct.crossDown) {
			int nextY = orbit.centerY + moving;

			if (nextY < back.bottom) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.bottom;
			}

			// 현재 y 위치에 맞는 x를 삼각형 왼쪽 변 위에서 계산
			orbit.centerX = center - ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY >= back.bottom) {
				orbit.centerX = back.left;
				orbit.centerY = back.bottom;
				orbit.direct.crossDown = false;
				orbit.direct.right = true;
			}
		}

		// 2. 왼쪽 아래 -> 오른쪽 아래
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

		// 3. 오른쪽 아래 -> 꼭대기
		else if (orbit.direct.crossUp) {
			int nextY = orbit.centerY - moving;

			if (nextY > back.top) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.top;
			}

			// 현재 y 위치에 맞는 x를 삼각형 오른쪽 변 위에서 계산
			orbit.centerX = center + ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY <= back.top) {
				orbit.centerX = center;
				orbit.centerY = back.top;
				orbit.direct.crossUp = false;
				orbit.direct.crossDown = true;
			}
		}
	}
	else if (orbit.spinOrbit == 1) {	// 시계 방향
		// 오른쪽 아래로 
		if (orbit.direct.crossDown) {
			int nextY = orbit.centerY + moving;

			if (nextY < back.bottom) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.bottom;
			}

			// 현재 y 위치에 맞는 x를 삼각형 왼쪽 변 위에서 계산
			orbit.centerX = center + ((orbit.centerY - back.top) * halfWidth) / height;

			if (orbit.centerY >= back.bottom) {
				orbit.centerX = back.right;
				orbit.centerY = back.bottom;
				orbit.direct.crossDown = false;
				orbit.direct.left = true;
			}
		}

		// 2. 오른쪽 아래 -> 왼쪽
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

		// 3. 왼쪽 아래 -> 꼭대기
		else if (orbit.direct.crossUp) {
			int nextY = orbit.centerY - moving;

			if (nextY > back.top) {
				orbit.centerY = nextY;
			}
			else {
				orbit.centerY = back.top;
			}

			// 현재 y 위치에 맞는 x를 삼각형 왼쪽 변 위에서 계산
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
	WndClass.lpszMenuName = NULL;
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
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	HDC hDC;
	PAINTSTRUCT ps;
	HBRUSH hBrush, oldBrush;
	HPEN hPen, oldPen;
	static Diagram backDiagram[diagramNum]{};	// 배경도형
	static Diagram selectDia[diagramNum]{};
	static Orbit orbit[diagramNum]{};	// 궤도를 도는 도형
	RECT rt;

	static double theta[diagramNum]{};
	static int checkNum[diagramNum]{};
	static int state[diagramNum];	// 현재 어디 면을 지나고 있는지 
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

		SetTimer(hWnd, 1, speed, NULL);
		SetTimer(hWnd, 2, speed, NULL);
		SetTimer(hWnd, 3, speed, NULL);
		SetTimer(hWnd, 4, speed, NULL);
		break;
	}
	case WM_CHAR:
	{
		switch (wParam) {
		case '1':
		{
			backDiagram[0].selectShape = true;
			for (int i = 1; i < diagramNum; ++i) {
				backDiagram[i].selectShape = false;
			}
			SetSelectDiagram(selectDia[0], backDiagram[0], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '2':
		{
			backDiagram[1].selectShape = true;
			backDiagram[0].selectShape = false;
			backDiagram[2].selectShape = false;
			backDiagram[3].selectShape = false;
			SetSelectDiagram(selectDia[1], backDiagram[1], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '3':
		{
			backDiagram[2].selectShape = true;
			backDiagram[0].selectShape = false;
			backDiagram[1].selectShape = false;
			backDiagram[3].selectShape = false;
			SetSelectDiagram(selectDia[2], backDiagram[2], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '4':
		{
			backDiagram[3].selectShape = true;
			for (int i = 0; i < diagramNum - 1; ++i) {
				backDiagram[i].selectShape = false;
			}
			SetSelectDiagram(selectDia[3], backDiagram[3], 20, 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'c':
		{
			
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					// 시계방향으로 돌 때 
					if (orbit[i].spinOrbit == 0) {
						orbit[i].spinOrbit = 1;
						if (backDiagram[i].shape == 2) {	//사각형일때 판정
							if (orbit[i].centerX == backDiagram[i].left && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.up = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;

							}
							else if (orbit[i].centerX < backDiagram[i].right && orbit[i].centerY == backDiagram[i].top) {
								orbit[i].direct.right = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.up = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
							}
							else if(orbit[i].centerX == backDiagram[i].right && orbit[i].centerY < backDiagram[i].bottom){
								orbit[i].direct.down = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.up = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
							}
							else if (orbit[i].centerX >= backDiagram[i].left && orbit[i].centerY >= backDiagram[i].bottom) {
								orbit[i].direct.left = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
								orbit[i].direct.right = false;
							}
						}
						else if (backDiagram[i].shape == 3) {	// 삼각형일떄의 판정
							if (orbit[i].direct.crossDown) {
								orbit[i].direct.crossUp = true;
								orbit[i].direct.right = false;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
							}
							else if (orbit[i].direct.crossUp) {
								orbit[i].direct.crossDown = true;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
							}
							else {
								orbit[i].direct.left = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
							}
						}
					}
					else {
						orbit[i].spinOrbit = 0;
						if (backDiagram[i].shape == 2) {
							if (orbit[i].centerX == backDiagram[i].left && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.up = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;

							}
							else if (orbit[i].centerX < backDiagram[i].right && orbit[i].centerY == backDiagram[i].top) {
								orbit[i].direct.right = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.up = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
							}
							else if (orbit[i].centerX == backDiagram[i].right && orbit[i].centerY < backDiagram[i].bottom) {
								orbit[i].direct.down = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.up = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
							}
							else if (orbit[i].centerX >= backDiagram[i].left && orbit[i].centerY >= backDiagram[i].bottom) {
								orbit[i].direct.left = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
								orbit[i].direct.right = false;
							}
						}
						else if (backDiagram[i].shape == 3) {
							if (orbit[i].direct.crossDown) {
								orbit[i].direct.crossUp = true;
								orbit[i].direct.right = false;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
							}
							else if (orbit[i].direct.crossUp) {
								orbit[i].direct.crossDown = true;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.left = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
							}
							else {
								orbit[i].direct.left = true;
								orbit[i].direct.crossDown = false;
								orbit[i].direct.crossUp = false;
								orbit[i].direct.right = false;
								orbit[i].direct.down = false;
								orbit[i].direct.up = false;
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
					// 반시계: 우상단에서 시작해서 위쪽(left방향)으로

					orbit[i].centerX = backDiagram[i].left;
					orbit[i].centerY = backDiagram[i].top;
					if (orbit[i].spinOrbit == 0) {  // 반시계
						orbit[i].direct.down = true;
						orbit[i].direct.left = false;
						orbit[i].direct.right = false;
						orbit[i].direct.up = false;
					}
					else {  // 시계
						orbit[i].direct.right = true;
						orbit[i].direct.down = false;
						orbit[i].direct.left = false;
						orbit[i].direct.up = false;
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
					if (orbit[i].spinOrbit == 0) {
						orbit[i].direct.crossDown = true;
					}
					break;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'm':
		{
			static bool push_m = false;
			if (!push_m) {
				for (int i = 0; i < diagramNum; ++i) {
					if (backDiagram[i].selectShape) {
						orbit[i].shape = 2;
						push_m = true;
						break;
					}
				}
			}
			else {
				for (int i = 0; i < diagramNum; ++i) {
					if (backDiagram[i].selectShape) {
						orbit[i].shape = 1;
						push_m = false;
						break;
					}
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'q':
		{
			PostQuitMessage(0);
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
			KillTimer(hWnd, 3);
			KillTimer(hWnd, 4);
			break;
		}
		}
		break;
	}
	case WM_LBUTTONDOWN:
	{

		for (int i = 0; i < diagramNum; ++i) {
			if (backDiagram[i].selectShape) {
				if (speed <= 0 || speed <= 15) {
					speed += 1;
				}
				else {
					speed -= 5;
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
		static Diagram save{};
		static bool swap = false;
		mx = LOWORD(lParam) - margin;
		my = HIWORD(lParam) - margin;
		if (!swap) {
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					save = backDiagram[i];
					swap = true;
					MoveDiagram(backDiagram[i], mx, my, diagramSize, backDiagram[i].shape);
					ResetOrbit(orbit[i], backDiagram[i]);
					SetSelectDiagram(selectDia[i], backDiagram[i], 20, 2);
					break;
				}
			}
		}
		else {
			for (int i = 0; i < diagramNum; ++i) {
				if (backDiagram[i].selectShape) {
					backDiagram[i] = save;
					ResetOrbit(orbit[i], backDiagram[i]);
					SetSelectDiagram(selectDia[i], backDiagram[i], 20, 2);
					swap = false;
					break;
				}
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
				if (orbit[0].spinOrbit == 0) {	// 반시계
					theta[0] += 0.05;

					if (theta[0] >= 2 * 3.141592) {
						theta[0] -= 2 * 3.141592;
					}
				}
				else {
					theta[0] -= 0.05;	// 1일때 시계
					if (theta[0] <= 2 * 3.141592) {
						theta[0] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[0], theta[0]);
			}
			else if (checkNum[0] == 2) {
				if (orbit[0].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					SpinReverseOrbit(orbit[0], backDiagram[0]);
				}
				else if (orbit[0].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
					SpinOrbit(orbit[0], backDiagram[0]);
				}
			}
			else if (checkNum[0] == 3) {
				if (orbit[0].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					TriangleSpin(orbit[0], backDiagram[0]);
				}
				else if (orbit[0].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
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
					if (theta[1] <= 2 * 3.141592) {
						theta[1] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[1], theta[1]);
			}
			else if (checkNum[1] == 2) {
				if (orbit[1].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					SpinReverseOrbit(orbit[1], backDiagram[1]);
				}
				else if (orbit[1].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
					SpinOrbit(orbit[1], backDiagram[1]);
				}
			}
			else if (checkNum[1] == 3) {
				if (orbit[1].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					TriangleSpin(orbit[1], backDiagram[1]);
				}
				else if (orbit[0].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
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
					if (theta[2] <= 2 * 3.141592) {
						theta[2] += 2 * 3.141592;
					}
				}

				UpdateOrbit(orbit[2], theta[2]);
			}
			else if (checkNum[2] == 2) {
				if (orbit[2].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					SpinReverseOrbit(orbit[2], backDiagram[2]);
				}
				else if (orbit[2].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
					SpinOrbit(orbit[2], backDiagram[2]);
				}
			}
			else if (checkNum[2] == 3) {
				if (orbit[2].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					TriangleSpin(orbit[2], backDiagram[2]);
				}
				else if (orbit[0].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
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
					if (theta[3] <= 2 * 3.141592) {
						theta[3] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[3], theta[3]);
			}
			else if (checkNum[3] == 2) {
				if (orbit[3].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					SpinReverseOrbit(orbit[3], backDiagram[3]);
				}
				else if (orbit[1].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
					SpinOrbit(orbit[3], backDiagram[3]);
				}
			}
			else if (checkNum[3] == 3) {
				if (orbit[3].spinOrbit == 0) {	// 1이면 시계 , 0이면 반시계
					TriangleSpin(orbit[3], backDiagram[3]);
				}
				else if (orbit[3].spinOrbit == 1) {	// 1이면 시계 , 0이면 반시계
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


		// 선택했을 때 먼저 그려지게 함
		for (int i = 0; i < diagramNum; ++i) {
			if (reversalKey[i]) {
				hPen = CreatePen(PS_SOLID, 3, RGB(235, 235, 235));
				oldPen = (HPEN)SelectObject(hDC, hPen);

				// 큰 배경 도형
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

				// 내부 작은 원
				int centerX = (right + left) / 2;
				int centerY = (bottom + top) / 2;
				HBRUSH centerBrush = CreateSolidBrush(RGB(178, 204, 255));
				HBRUSH oldBrush1 = (HBRUSH)SelectObject(hDC, centerBrush);

				Ellipse(hDC, centerX - orbitSize, centerY - orbitSize,
					centerX + orbitSize, centerY + orbitSize);
				SelectObject(hDC, oldBrush1);
				DeleteObject(centerBrush);

				// 공전 도형도 같이 반전
				HBRUSH orbitBrush = CreateSolidBrush(RGB(255, 0, 0));
				HBRUSH oldBrush3 = (HBRUSH)SelectObject(hDC, orbitBrush);

				if (orbit[i].shape == 2) {
					Rectangle(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else {
					Ellipse(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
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
					Rectangle(hDC, selectDia[i].left, selectDia[i].top
						, selectDia[i].right, selectDia[i].bottom);
				}
				SelectObject(hDC, oldPen);
				DeleteObject(hPen);


				// 배경 도형
				int left = backDiagram[i].left;
				int top = backDiagram[i].top;
				int right = backDiagram[i].right;
				int bottom = backDiagram[i].bottom;
				if (backDiagram[i].shape == 2) {
					Rectangle(hDC, left, top, right, bottom);
				}
				else if (backDiagram[i].shape == 3) {
					POINT pt[3]{ };
					int centerX = (right + left) / 2;
					pt[0] = { centerX, top };
					pt[1] = { left, bottom };
					pt[2] = { right, bottom };
					Polygon(hDC, pt, 3);
				}
				else { Ellipse(hDC, left, top, right, bottom); }

				// 내부 작은 원
				hBrush = CreateSolidBrush(RGB(255, 167, 167));
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int centerX = (right + left) / 2;
				int centerY = (bottom + top) / 2;
				Ellipse(hDC, centerX - orbitSize, centerY - orbitSize,
					centerX + orbitSize, centerY + orbitSize);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);

				// 공전하는 원
				hBrush = CreateSolidBrush(RGB(178, 204, 255));
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);
				if (orbit[i].shape == 2) {
					Rectangle(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}
				else {
					Ellipse(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
						orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
				}

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
		}
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		KillTimer(hWnd, 1);
		KillTimer(hWnd, 2);
		KillTimer(hWnd, 3);
		KillTimer(hWnd, 4);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}