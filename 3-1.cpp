#include <windows.h>
#include <random>

using namespace std;

const int sizeB = 30;
const int step = 40;

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution uid(2, 16);

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

struct Diagram {
	int center_x{};
	int center_y{};
	bool right_move = false;
	bool down_move = false;

};

void Right_Move(Diagram& diagram, const RECT& rect ,int sizeX, int sizeY, bool& move) {
	if (move) {
		if (sizeX + step < rect.right - sizeB) {
			diagram.center_x += step;
		}
		else {
			if (sizeY + step <= rect.bottom - sizeB) {
				diagram.center_y += step;
				move = false;
			}
		}
	}
	else {
		if (sizeX - step > rect.left + sizeB) {
			diagram.center_x -= step;
		}
		else {
			if (sizeY + step <= rect.bottom - sizeB) {
				diagram.center_y += step;
				move = true;
			}
		}
	}
}

void Down_Move(Diagram& diagram, const RECT& rect, int sizeX, int sizeY, bool& move) {
	if (move) {
		if (sizeY + step < rect.bottom - sizeB) {
			diagram.center_y += step;
		}
		else {
			if (sizeX + step <= rect.right - sizeB) {
				diagram.center_x += step;
				move = false;
			}
		}
	}
	else {
		if (sizeY + step < rect.top + sizeB) {
			diagram.center_y -= step;
		}
		else {
			if (sizeX + step <= rect.right - sizeB) {
				diagram.center_x += step;
				move = true;
			}
		}
	}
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
		100, 100, 1280, 720,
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
	static Diagram diagram{};
	static int mx, my{};
	static bool check{};
	static int DiagramXSize;
	static int DiagramYSize;
	switch (msg) {
	case WM_CREATE: {
		check = false;
		break;
	}
	case WM_CHAR:
	{
		switch (wParam) {
		case 'h':
		{
			diagram.right_move = true;
			SetTimer(hWnd, 1, 100, NULL);
			break;
		}
		case 'v':
		{
			diagram.down_move = true;
			SetTimer(hWnd, 1, 100, NULL);
			break;
		}
		}
		break;
	}
	case WM_LBUTTONDOWN:
	{
		check = true;
		mx = LOWORD(lParam);
		my = HIWORD(lParam);
		diagram.center_x = mx;
		diagram.center_y = my;
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_TIMER:
	{
		RECT rect;
		GetClientRect(hWnd, &rect);
		DiagramXSize = diagram.center_x + sizeB;
		DiagramYSize = diagram.center_y + sizeB;
		if (diagram.right_move) {
			static bool move = true;
			Right_Move(diagram, rect, DiagramXSize, DiagramYSize, move);
		}
		else if (diagram.down_move) {
			static bool down_move = true;
			Down_Move(diagram, rect, DiagramXSize, DiagramYSize, down_move);
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		if (check) {
			hBrush = CreateSolidBrush(RGB(255, 0, 0));
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int left = diagram.center_x;
			int right = diagram.center_x + sizeB;
			int top = diagram.center_y;
			int bottom = diagram.center_y + sizeB;

			Rectangle(hDC, left, top, right, bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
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
