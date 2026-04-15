#include <windows.h>
#include <math.h>
using namespace std;

const int diagramNum = 4;
const int margin = 50;
const int orbitSize = 15;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

struct Diagram {
	int left;
	int	right;
	int top;
	int bottom;
	int shape;	// 1이면 원 2면 사각형, 3이면 삼각형
	bool selectShape;
};

struct Orbit {
	int centerX;
	int centerY;
	int shape;
};

void SetDiagram(Diagram& d, int left, int top, int size, int shape) {
	d.left = left;
	d.top = top;
	d.right = left + size;
	d.bottom = top + size;
	d.shape = shape;
	d.selectShape = false;
}

void InitOrbit(Orbit& orbit, const Diagram& backGround) {
	orbit.centerX = backGround.right;
	orbit.centerY = (backGround.bottom + backGround.top) / 2;
	orbit.shape = 1;
}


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
	static Diagram backDiagram[diagramNum]{};	// 배경도형
	static Orbit orbit[diagramNum]{};	// 궤도를 도는 도형
	RECT rt;
	static int diagramSize;
	switch (msg) {
	case WM_CREATE: {
		GetClientRect(hWnd, &rt);

		int cWidth = rt.right - rt.left;
		int cHeight = rt.bottom - rt.top;

		diagramSize = min((cWidth - margin * 3) / 2, (cHeight - margin * 3) / 2);

		SetDiagram(backDiagram[0], margin, margin, diagramSize, 1);
		SetDiagram(backDiagram[1], margin*2 + diagramSize, margin, diagramSize, 1);
		SetDiagram(backDiagram[2], margin, margin * 2 + diagramSize, diagramSize, 1);
		SetDiagram(backDiagram[3], margin * 2 + diagramSize, margin * 2 + diagramSize, diagramSize, 1);

		for (int i = 0; i < diagramNum; ++i) {
			InitOrbit(orbit[i], backDiagram[i]);
		}
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam) 
		{
		
		}
		
		break;
	}
	case WM_CHAR:
	{
		switch (wParam) {
		case '1':
		{

		}
		case 'q':
		{
			PostQuitMessage(0);
			KillTimer(hWnd, 1);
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
	case WM_TIMER:
	{
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		for (int i = 0; i < diagramNum; ++i) {
			// 배경 도형
			int left = backDiagram[i].left;
			int top = backDiagram[i].top;
			int right = backDiagram[i].right;
			int bottom = backDiagram[i].bottom;
			Ellipse(hDC, left, top, right, bottom);

			// 내부 작은 원
			int centerX = (right + left) / 2;
			int centerY = (bottom + top) / 2;
			Ellipse(hDC, centerX - orbitSize, centerY - orbitSize,
				centerX + orbitSize, centerY + orbitSize);

			// 공전하는 원
			for (int i = 0; i < diagramNum; ++i) {
				Ellipse(hDC, orbit[i].centerX - orbitSize, orbit[i].centerY - orbitSize,
					orbit[i].centerX + orbitSize, orbit[i].centerY + orbitSize);
			}
		}



		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}