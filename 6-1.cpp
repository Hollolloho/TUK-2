#include <windows.h>
#include <vector>
#include <random>
#include "6-1.h"

using namespace std;

HINSTANCE g_hInst;
HWND g_hWnd;
HWND g_hDlg;
LPCTSTR lpszClass = L"WindowProgramming61";
LPCTSTR lpszWindowName = L"Window Title Name";

enum ShapeType
{
	ShapeRectangle,
	ShapeCircle
};

struct ShapeInfo
{
	ShapeType type;
	POINT center;
	int size;
	COLORREF color;
};

const int TIMER_MOVE = 1;

ShapeInfo g_shape = { ShapeRectangle, { 120, 120 }, 30, RGB(255, 0, 0) };
vector<POINT> g_path;
bool g_grid = true;
bool g_drawPath = false;
bool g_dragging = false;
int g_speed = 3;
int g_moveIndex = 0;

random_device g_rd;
mt19937 g_gen(g_rd());

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
	{
		CheckRadioButton(hDlg, IDC_SHAPE_RECT, IDC_SHAPE_CIRCLE, IDC_SHAPE_RECT);
		CheckRadioButton(hDlg, IDC_SIZE_SMALL, IDC_SIZE_LARGE, IDC_SIZE_MEDIUM);
		CheckRadioButton(hDlg, IDC_GRID_ON, IDC_GRID_OFF, IDC_GRID_ON);
		CheckDlgButton(hDlg, IDC_COLOR_RED, BST_CHECKED);
		CheckDlgButton(hDlg, IDC_COLOR_GREEN, BST_UNCHECKED);
		CheckDlgButton(hDlg, IDC_COLOR_BLUE, BST_UNCHECKED);
		return TRUE;
	}
	case WM_COMMAND:
	{
		int id = LOWORD(wParam);

		if (id == IDC_COLOR_RED || id == IDC_COLOR_GREEN || id == IDC_COLOR_BLUE)
		{
			CheckDlgButton(hDlg, IDC_COLOR_RED, id == IDC_COLOR_RED ? BST_CHECKED : BST_UNCHECKED);
			CheckDlgButton(hDlg, IDC_COLOR_GREEN, id == IDC_COLOR_GREEN ? BST_CHECKED : BST_UNCHECKED);
			CheckDlgButton(hDlg, IDC_COLOR_BLUE, id == IDC_COLOR_BLUE ? BST_CHECKED : BST_UNCHECKED);
		}

		if (IsDlgButtonChecked(hDlg, IDC_SHAPE_CIRCLE) == BST_CHECKED) g_shape.type = ShapeCircle;
		else g_shape.type = ShapeRectangle;

		if (IsDlgButtonChecked(hDlg, IDC_SIZE_SMALL) == BST_CHECKED) g_shape.size = 15;
		else if (IsDlgButtonChecked(hDlg, IDC_SIZE_LARGE) == BST_CHECKED) g_shape.size = 45;
		else g_shape.size = 30;

		if (IsDlgButtonChecked(hDlg, IDC_COLOR_GREEN) == BST_CHECKED) g_shape.color = RGB(0, 180, 0);
		else if (IsDlgButtonChecked(hDlg, IDC_COLOR_BLUE) == BST_CHECKED) g_shape.color = RGB(0, 80, 255);
		else g_shape.color = RGB(255, 0, 0);

		g_grid = IsDlgButtonChecked(hDlg, IDC_GRID_ON) == BST_CHECKED;

		if (id == IDC_BTN_DRAW)
		{
			RECT client;
			GetClientRect(g_hWnd, &client);

			uniform_int_distribution<int> rndX(client.left + g_shape.size, client.right - g_shape.size);
			uniform_int_distribution<int> rndY(client.top + g_shape.size, client.bottom - g_shape.size);

			g_shape.center.x = rndX(g_gen);
			g_shape.center.y = rndY(g_gen);
			g_path.clear();
			g_drawPath = true;
			g_moveIndex = 0;
			KillTimer(g_hWnd, TIMER_MOVE);
		}
		else if (id == IDC_BTN_MOVE)
		{
			if (!g_path.empty())
			{
				g_moveIndex = 0;
				SetTimer(g_hWnd, TIMER_MOVE, 16, NULL);
			}
		}
		else if (id == IDC_BTN_SPEED_UP)
		{
			if (g_speed < 20) g_speed++;
		}
		else if (id == IDC_BTN_SPEED_DOWN)
		{
			if (g_speed > 1) g_speed--;
		}
		else if (id == IDC_BTN_QUIT)
		{
			DestroyWindow(g_hWnd);
		}

		InvalidateRect(g_hWnd, NULL, FALSE);
		return TRUE;
	}
	case WM_CLOSE:
		DestroyWindow(hDlg);
		g_hDlg = NULL;
		return TRUE;
	}

	return FALSE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_CREATE:
	{
		g_hWnd = hWnd;
		g_hDlg = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG61), hWnd, DialogProc);
		ShowWindow(g_hDlg, SW_SHOW);
		SetWindowPos(g_hDlg, HWND_TOP, 650, 80, 0, 0, SWP_NOSIZE);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		int x = LOWORD(lParam);
		int y = HIWORD(lParam);
		RECT client;
		GetClientRect(hWnd, &client);
		int dx = x - g_shape.center.x;
		int dy = y - g_shape.center.y;

		if (g_drawPath &&
			x >= client.left && x <= client.right &&
			y >= client.top && y <= client.bottom &&
			dx * dx + dy * dy <= 20 * 20)
		{
			SetCapture(hWnd);
			g_dragging = true;
			g_path.clear();
			g_path.push_back(g_shape.center);
			g_path.push_back({ x, y });
			InvalidateRect(hWnd, NULL, FALSE);
		}
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		if (g_dragging)
		{
			int x = LOWORD(lParam);
			int y = HIWORD(lParam);
			RECT client;
			GetClientRect(hWnd, &client);

			if (x >= client.left && x <= client.right && y >= client.top && y <= client.bottom)
			{
				g_path.push_back({ x, y });
				InvalidateRect(hWnd, NULL, FALSE);
			}
		}
		return 0;
	}
	case WM_LBUTTONUP:
	{
		if (g_dragging)
		{
			g_dragging = false;
			ReleaseCapture();
		}
		return 0;
	}
	case WM_TIMER:
	{
		if (wParam == TIMER_MOVE)
		{
			if (g_path.empty() || g_moveIndex >= (int)g_path.size())
			{
				KillTimer(hWnd, TIMER_MOVE);
				return 0;
			}

			POINT target = g_path[g_moveIndex];
			int dx = target.x - g_shape.center.x;
			int dy = target.y - g_shape.center.y;

			if (dx * dx + dy * dy <= g_speed * g_speed)
			{
				g_shape.center = target;
				g_moveIndex++;
			}
			else
			{
				if (dx > 0) g_shape.center.x += dx < g_speed ? dx : g_speed;
				if (dx < 0) g_shape.center.x -= -dx < g_speed ? -dx : g_speed;
				if (dy > 0) g_shape.center.y += dy < g_speed ? dy : g_speed;
				if (dy < 0) g_shape.center.y -= -dy < g_speed ? -dy : g_speed;
			}

			InvalidateRect(hWnd, NULL, FALSE);
		}
		return 0;
	}
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hDC = BeginPaint(hWnd, &ps);

		RECT client;
		GetClientRect(hWnd, &client);
		int width = client.right - client.left;
		int height = client.bottom - client.top;

		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, width, height);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		FillRect(memDC, &client, (HBRUSH)GetStockObject(WHITE_BRUSH));

		if (g_grid)
		{
			HPEN gridPen = CreatePen(PS_DOT, 1, RGB(210, 210, 210));
			HPEN oldPen = (HPEN)SelectObject(memDC, gridPen);

			for (int x = 0; x <= width; x += 25)
			{
				MoveToEx(memDC, x, 0, NULL);
				LineTo(memDC, x, height);
			}
			for (int y = 0; y <= height; y += 25)
			{
				MoveToEx(memDC, 0, y, NULL);
				LineTo(memDC, width, y);
			}

			SelectObject(memDC, oldPen);
			DeleteObject(gridPen);
		}

		if (g_path.size() >= 2)
		{
			HPEN pathPen = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
			HPEN oldPen = (HPEN)SelectObject(memDC, pathPen);

			MoveToEx(memDC, g_path[0].x, g_path[0].y, NULL);
			for (int i = 1; i < (int)g_path.size(); i++)
			{
				LineTo(memDC, g_path[i].x, g_path[i].y);
			}

			SelectObject(memDC, oldPen);
			DeleteObject(pathPen);
		}

		HBRUSH shapeBrush = CreateSolidBrush(g_shape.color);
		HBRUSH oldBrush = (HBRUSH)SelectObject(memDC, shapeBrush);
		HPEN shapePen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(memDC, shapePen);

		int left = g_shape.center.x - g_shape.size;
		int top = g_shape.center.y - g_shape.size;
		int right = g_shape.center.x + g_shape.size;
		int bottom = g_shape.center.y + g_shape.size;

		if (g_shape.type == ShapeCircle) Ellipse(memDC, left, top, right, bottom);
		else Rectangle(memDC, left, top, right, bottom);

		SelectObject(memDC, oldPen);
		SelectObject(memDC, oldBrush);
		DeleteObject(shapePen);
		DeleteObject(shapeBrush);

		BitBlt(hDC, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

		SelectObject(memDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_DESTROY:
	{
		KillTimer(hWnd, TIMER_MOVE);

		if (g_hDlg != NULL)
		{
			DestroyWindow(g_hDlg);
			g_hDlg = NULL;
		}

		PostQuitMessage(0);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
	g_hInst = hInstance;

	WNDCLASS WndClass = {};
	WndClass.lpfnWndProc = WndProc;
	WndClass.hInstance = hInstance;
	WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	WndClass.lpszMenuName = NULL;
	WndClass.lpszClassName = lpszClass;
	RegisterClass(&WndClass);

	HWND hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		80,
		80,
		800,
		600,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (g_hDlg == NULL || !IsDialogMessage(g_hDlg, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int)msg.wParam;
}
