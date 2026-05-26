#include <windows.h>

using namespace std;

const int sizeB = 30;
const int step = 40;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-1";

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

struct Diagram {
	int pos_x{};
	int pos_y{};
	bool right_move = false;
	bool down_move = false;
	bool cross_move = false;
};

void Right_Move(Diagram& diagram, const RECT& rect, int sizeX, int sizeY, bool& move, bool& downPending) {
	int rightLimit = rect.right - sizeB;
	int leftLimit = rect.left;
	int bottomLimit = rect.bottom - sizeB;

	// 이전 프레임에서 벽에 닿았으면 이번 프레임은 아래로만 이동
	if (downPending) {
		if (diagram.pos_y + step <= bottomLimit) {
			diagram.pos_y += step;
		}
		else {
			diagram.pos_y = 0;
		}

		downPending = false;
		move = !move;
		return;
	}

	// 오른쪽으로 이동
	if (move) {
		if (diagram.pos_x + step <= rightLimit) {
			diagram.pos_x += step;
		}
		else {
			diagram.pos_x = rightLimit;
			downPending = true;
		}
	}
	// 왼쪽으로 이동
	else {
		if (diagram.pos_x - step >= leftLimit) {
			diagram.pos_x -= step;
		}
		else {
			diagram.pos_x = leftLimit;
			downPending = true;
		}
	}
}

void Down_Move(Diagram& diagram, const RECT& rect, int sizeX, int sizeY, bool& down_move, bool& addX) {
	int rightLimit = rect.right - sizeB;
	int topLimit = rect.top;
	int bottomLimit = rect.bottom - sizeB;

	// 이전 프레임에서 위/아래 끝에 닿았으면 이번 프레임은 x만 이동
	if (addX) {
		if (diagram.pos_x + step <= rightLimit) {
			diagram.pos_x += step;
		}
		else {
			diagram.pos_x = 0;
			diagram.pos_y = 0;
			down_move = true;
		}

		addX = false;
		down_move = !down_move;
		return;
	}

	// 아래로 이동
	if (down_move) {
		if (diagram.pos_y + step <= bottomLimit) {
			diagram.pos_y += step;
		}
		else {
			diagram.pos_y = bottomLimit;
			addX = true;
		}
	}
	// 위로 이동
	else {
		if (diagram.pos_y - step >= topLimit) {
			diagram.pos_y -= step;
		}
		else {
			diagram.pos_y = topLimit;
			addX = true;
		}
	}
}

void Cross_Move(Diagram& diagram, const RECT& rect, int& dx, int& dy) {
	int nextX = diagram.pos_x + dx;
	int nextY = diagram.pos_y + dy;

	if (nextX + sizeB > rect.right) {
		nextX = rect.right - sizeB;
		dx = -dx;
	}
	else if (nextX - sizeB < rect.left) {
		nextX = rect.left;
		dx = -dx;
	}

	if (nextY + sizeB > rect.bottom) {
		nextY = rect.bottom - sizeB;
		dy = -dy;
	}
	else if (nextY - sizeB < rect.top) {
		nextY = rect.top;
		dy = -dy;
	}

	diagram.pos_x = nextX;
	diagram.pos_y = nextY;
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

	// 이동 상태용 flag
	static bool move = true;
	static bool downPending = false;
	static bool down_move = true;
	static bool addX = false;
	static int dx = step;
	static int dy = step;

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

			move = true;
			downPending = false;

			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case 'v':
		{
			diagram.down_move = true;
			diagram.right_move = false;
			diagram.cross_move = false;

			down_move = true;
			addX = false;

			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case 's':
		{
			diagram.cross_move = true;
			diagram.right_move = false;
			diagram.down_move = false;

			dx = step;
			dy = step;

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
		diagram.pos_x = mx;
		diagram.pos_y = my;
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_TIMER:
	{
		RECT rect;
		GetClientRect(hWnd, &rect);
		DiagramXSize = diagram.pos_x + sizeB;
		DiagramYSize = diagram.pos_y + sizeB;

		if (diagram.right_move) {
			Right_Move(diagram, rect, DiagramXSize, DiagramYSize, move, downPending);
		}
		else if (diagram.down_move) {
			Down_Move(diagram, rect, DiagramXSize, DiagramYSize, down_move, addX);
		}
		else if (diagram.cross_move) {
			Cross_Move(diagram, rect, dx, dy);
		}

		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		if (check) {
			hBrush = CreateSolidBrush(RGB(255, 0, 0));
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int left = diagram.pos_x;
			int right = diagram.pos_x + sizeB;
			int top = diagram.pos_y;
			int bottom = diagram.pos_y + sizeB;

			Rectangle(hDC, left, top, right, bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else if (drawRect) {
			hBrush = CreateSolidBrush(RGB(255, 0, 0));
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int left = diagram.pos_x;
			int right = diagram.pos_x + sizeB;
			int top = diagram.pos_y;
			int bottom = diagram.pos_y + sizeB;

			Rectangle(hDC, left, top, right, bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else if (drawCircle) {
			hBrush = CreateSolidBrush(RGB(255, 0, 0));
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int left = diagram.pos_x - sizeB;
			int right = diagram.pos_x + sizeB;
			int top = diagram.pos_y - sizeB;
			int bottom = diagram.pos_y + sizeB;

			Ellipse(hDC, left, top, right, bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		else if (drawTrian) {
			hBrush = CreateSolidBrush(RGB(255, 0, 0));
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			POINT point[3]{};
			point[0] = { diagram.pos_x, diagram.pos_y };
			point[1] = { diagram.pos_x - sizeB , diagram.pos_y + sizeB };
			point[2] = { diagram.pos_x + sizeB , diagram.pos_y + sizeB };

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