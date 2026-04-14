#include <windows.h>

using namespace std;

const int sizeB = 30;
const int step = 40;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

struct Diagram {
	int center_x{};
	int center_y{};
	bool right_move = false;
	bool down_move = false;
	bool cross_move = false;

};

void Right_Move(Diagram& diagram, const RECT& rect, int sizeX, int sizeY, bool& move) {
	if (move) {
		if (sizeX + step < rect.right - sizeB) {
			diagram.center_x += step;
		}
		else {
			if (sizeY + step <= rect.bottom - sizeB) {
				diagram.center_y += step;
				move = false;
			}
			else {
				diagram.center_y = 0;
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
			else {
				diagram.center_y = 0;
				move = true;
			}
		}
	}
}

void Down_Move(Diagram& diagram, const RECT& rect, int sizeX, int sizeY, bool& down_move) {
	if (down_move) {
		if (sizeY + step < rect.bottom - sizeB) {
			diagram.center_y += step;
		}
		else {
			if (sizeX + step <= rect.right - sizeB) {
				diagram.center_x += step;
				down_move = false;
			}
			else {
				diagram.center_x = 0;
				diagram.center_y = 0;
				down_move = true;
			}
		}
	}
	else {
		if (sizeY - step > rect.top + sizeB) {
			diagram.center_y -= step;
		}
		else {
			if (sizeX + step <= rect.right - sizeB) {
				diagram.center_x += step;
				down_move = true;
			}
			else {
				diagram.center_x = 0;
				diagram.center_y = 0;
				down_move = true;
			}
		}
	}
}

void Cross_Move(Diagram& diagram, const RECT& rect) {
	static int dx = step;   // +면 오른쪽, -면 왼쪽
	static int dy = step;   // +면 아래, -면 위

	// 다음 위치를 먼저 계산
	int nextX = diagram.center_x + dx;
	int nextY = diagram.center_y + dy;

	// 좌우 벽 검사
	if (nextX + sizeB > rect.right || nextX - sizeB < rect.left) {
		dx = -dx;
	}

	// 상하 벽 검사
	if (nextY + sizeB > rect.bottom || nextY - sizeB < rect.top) {
		dy = -dy;
	}

	// 방향 반영 후 실제 이동
	diagram.center_x += dx;
	diagram.center_y += dy;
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
		static Diagram diagram{};
		static int mx, my{};
		static bool drawRect = false;
		static bool drawTrian = false;
		static bool drawCircle = false;
		static bool check{};
		static int DiagramXSize;
		static int DiagramYSize;
		static int speed = 100;
		switch (msg) {
		case WM_CREATE: {
			check = false;
			break;
		}
		case WM_KEYDOWN:
		{
			switch (wParam)
			{
			case VK_OEM_PLUS:
			{
				speed -= 20;
				if (speed < 10) {
					speed = 10;
				}
				SetTimer(hWnd, 1, speed, NULL);
				break;
			}
			case VK_OEM_MINUS:
			{
				speed += 100;
				if (speed > 800) {
					speed = 800;
				}
				SetTimer(hWnd, 1, speed, NULL);
				break;
			}
			}
			break;
		}
		case WM_CHAR:
		{
			switch (wParam) {
			case 'r':
			{
				drawRect = true;
				check = false;
				drawTrian = false;
				drawCircle = false;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			case 'e':
			{
				drawCircle = true;
				check = false;
				drawRect = false;
				drawTrian = false;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			case 't':
			{
				drawTrian = true;
				check = false;
				drawCircle = false;
				drawRect = false;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			case 'h':
			{
				diagram.right_move = true;
				diagram.down_move = false;
				diagram.cross_move = false;
				SetTimer(hWnd, 1, speed, NULL);
				break;
			}
			case 'v':
			{
				diagram.down_move = true;
				diagram.right_move = false;
				diagram.cross_move = false;
				SetTimer(hWnd, 1, speed, NULL);
				break;
			}
			case 's':
			{
				diagram.cross_move = true;
				diagram.right_move = false;
				diagram.down_move = false;
				SetTimer(hWnd, 1, speed, NULL);
				break;
			}
			case 'p':
			{
				diagram.down_move = false;
				diagram.right_move = false;
				diagram.cross_move = false;
				break;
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
			else if (diagram.cross_move) {
				Cross_Move(diagram, rect);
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
			else if (drawRect) {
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
			else if (drawCircle) {
				hBrush = CreateSolidBrush(RGB(255, 0, 0));
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int left = diagram.center_x - sizeB;
				int right = diagram.center_x + sizeB;
				int top = diagram.center_y - sizeB;
				int bottom = diagram.center_y + sizeB;

				Ellipse(hDC, left, top, right, bottom);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
			else if (drawTrian) {
				hBrush = CreateSolidBrush(RGB(255, 0, 0));
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);
				POINT point[3]{};
				point[0] = { diagram.center_x, diagram.center_y };
				point[1] = { diagram.center_x - sizeB , diagram.center_y + sizeB };
				point[2] = { diagram.center_x + sizeB , diagram.center_y + sizeB };

				Polygon(hDC, point, 3);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
			EndPaint(hWnd, &ps);
			break;

		}
		case WM_DESTROY: {
			PostQuitMessage(0);
			KillTimer(hWnd, 1);
			break;
		}
		}
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}