#include "3-2.h"
using namespace std;

const int diagramNum = 4;
const int margin = 50;
const int orbitSize = 15;
const int move = 15;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";

void SetDiagram(Diagram& d, int left, int top, int size, int shape) {
	d.left = left + margin;
	d.top = top + margin;
	d.right = left + size - margin;
	d.bottom = top + size - margin;
	d.shape = shape;
	d.selectShape = false;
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
	// 큰 원의 중심
	orbit.orbitCenterX = (backGround.left + backGround.right) / 2;
	orbit.orbitCenterY = (backGround.top + backGround.bottom) / 2;

	// 공전 반지름
	orbit.radius = (backGround.right - backGround.left) / 2;

	orbit.shape = 1;

	// 시작 위치: 오른쪽 끝
	orbit.centerX = orbit.orbitCenterX + orbit.radius;
	orbit.centerY = orbit.orbitCenterY;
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
	WndClass.style = CS_HREDRAW | CS_VREDRAW;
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
	static int diagramSize;
	static bool check[diagramNum]{ false };
	static bool push_c = true;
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

		SetTimer(hWnd, 1, 30, NULL);
		SetTimer(hWnd, 2, 30, NULL);
		SetTimer(hWnd, 3, 30, NULL);
		SetTimer(hWnd, 4, 30, NULL);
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
			if (push_c) {
				for (int i = 0; i < diagramNum; ++i) {
					if (backDiagram[i].selectShape) {
						check[i] = true;
						push_c = false;
						break;
					}
				}
			}
			else {
				for (int i = 0; i < diagramNum; ++i) {
					if (backDiagram[i].selectShape) {
						check[i] = false;
						push_c = true;
						break;
					}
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
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_TIMER: {
		if (wParam == 1) {
			checkNum[0] = CheckShape(backDiagram[0]);
			if (checkNum[0] == 1) {
				if (!check[0]) {
					theta[0] += 0.05;

					if (theta[0] >= 2 * 3.141592) {
						theta[0] -= 2 * 3.141592;
					}
				}
				else {
					theta[0] -= 0.05;
					if (theta[0] <= 2 * 3.141592) {
						theta[0] += 2 * 3.141592;
					}
				}
				UpdateOrbit(orbit[0], theta[0]);
			}
			else if (checkNum[0] == 2) {
				// 오른쪽 이동
				if (orbit[0].centerX + move <= backDiagram[0].right && 
					orbit[0].centerY == backDiagram[0].top) 
				{
					orbit[0].centerX += move;
					break;
				}
				// 아래로 이동
				else if (orbit[0].centerY + move <= backDiagram[0].bottom
					&& orbit[0].centerX == backDiagram[0].right) {
					orbit[0].centerY += move;
					break;
				}
				else if (orbit[0].centerX - move >= backDiagram[0].left &&
					orbit[0].centerY == backDiagram[0].bottom) {
					orbit[0].centerX -= move;
					break;
				}
				else if (orbit[0].centerY - move >= backDiagram[0].top &&
					orbit[0].centerX == backDiagram[0].left) {
					orbit[0].centerY -= move;
					break;
				}
			}
			
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 2) {
			if (!check[1]) {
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

	
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 3) {
			if (!check[2]) {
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
	
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == 4) {
			if (!check[3]) {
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

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		// 선택했을 때 먼저 그려지게 함
		for (int i = 0; i < diagramNum; ++i) {
			hPen = CreatePen(PS_SOLID, 3, RGB(0, 0, 0));
			oldPen = (HPEN)SelectObject(hDC, hPen);

			if (backDiagram[i].selectShape) {
				Rectangle(hDC, selectDia[i].left, selectDia[i].top
					, selectDia[i].right, selectDia[i].bottom);
			}
			SelectObject(hDC, oldPen);
			DeleteObject(hPen);
		}

		for (int i = 0; i < diagramNum; ++i) {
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
				int centerX = right - left;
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
		}

		// 공전하는 원
		for (int i = 0; i < diagramNum; ++i) {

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