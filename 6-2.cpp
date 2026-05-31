#include <windows.h>
#include <vector>
#include <cmath>
#include "6-2.h"

using namespace std;

HINSTANCE g_hInst;
HWND g_hWnd;
HWND g_hDlg;
LPCTSTR lpszClass = L"WindowProgramming62";
LPCTSTR lpszWindowName = L"Window Title Name";

enum CurveType
{
	CurveSin,
	CurveHalfCircle,
	CurveSpring,
	CurveStair
};

const int TIMER_MOVE_PATH = 1;
const int TIMER_CIRCLE = 2;
const double PI = 3.14159265358979323846;

CurveType g_curve = CurveSin;
int g_offsetX = 0;
int g_offsetY = 0;
int g_moveMode = 0;
int g_circleIndex = 0;
bool g_circleMove = false;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
	{
		CheckRadioButton(hDlg, IDC_CURVE_SIN, IDC_CURVE_STAIR, IDC_CURVE_SIN);
		CheckDlgButton(hDlg, IDC_COLOR_CYAN, BST_CHECKED);
		CheckDlgButton(hDlg, IDC_COLOR_MAGENTA, BST_UNCHECKED);
		CheckDlgButton(hDlg, IDC_COLOR_YELLOW, BST_UNCHECKED);
		CheckDlgButton(hDlg, IDC_COLOR_REVERSE, BST_UNCHECKED);
		return TRUE;
	}
	case WM_COMMAND:
	{
		int id = LOWORD(wParam);

		if (id >= IDC_CURVE_SIN && id <= IDC_CURVE_STAIR)
		{
			if (id == IDC_CURVE_HALF) g_curve = CurveHalfCircle;
			else if (id == IDC_CURVE_SPRING) g_curve = CurveSpring;
			else if (id == IDC_CURVE_STAIR) g_curve = CurveStair;
			else g_curve = CurveSin;

			g_circleIndex = 0;
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
		else if (id == IDC_BTN_MOVE_X)
		{
			g_moveMode = 1;
			g_circleMove = false;
			KillTimer(g_hWnd, TIMER_CIRCLE);
			SetTimer(g_hWnd, TIMER_MOVE_PATH, 30, NULL);
		}
		else if (id == IDC_BTN_MOVE_Y)
		{
			g_moveMode = 2;
			g_circleMove = false;
			KillTimer(g_hWnd, TIMER_CIRCLE);
			SetTimer(g_hWnd, TIMER_MOVE_PATH, 30, NULL);
		}
		else if (id == IDC_BTN_STOP)
		{
			g_moveMode = 0;
			g_circleMove = false;
			KillTimer(g_hWnd, TIMER_MOVE_PATH);
			KillTimer(g_hWnd, TIMER_CIRCLE);
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
		else if (id == IDC_BTN_RESET || id == IDC_BTN_OK)
		{
			CheckRadioButton(hDlg, IDC_CURVE_SIN, IDC_CURVE_STAIR, IDC_CURVE_SIN);
			CheckDlgButton(hDlg, IDC_COLOR_CYAN, BST_CHECKED);
			CheckDlgButton(hDlg, IDC_COLOR_MAGENTA, BST_UNCHECKED);
			CheckDlgButton(hDlg, IDC_COLOR_YELLOW, BST_UNCHECKED);
			CheckDlgButton(hDlg, IDC_COLOR_REVERSE, BST_UNCHECKED);

			g_curve = CurveSin;
			g_offsetX = 0;
			g_offsetY = 0;
			g_moveMode = 0;
			g_circleIndex = 0;
			g_circleMove = false;
			KillTimer(g_hWnd, TIMER_MOVE_PATH);
			KillTimer(g_hWnd, TIMER_CIRCLE);
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
		else if (id == IDC_BTN_CIRCLE_MOVE)
		{
			g_moveMode = 0;
			g_circleMove = true;
			g_circleIndex = 0;
			KillTimer(g_hWnd, TIMER_MOVE_PATH);
			SetTimer(g_hWnd, TIMER_CIRCLE, 25, NULL);
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
		else if (id == IDC_BTN_CANCEL)
		{
			DestroyWindow(hDlg);
			g_hDlg = NULL;
		}
		else if (id >= IDC_COLOR_CYAN && id <= IDC_COLOR_REVERSE)
		{
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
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
		g_hDlg = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG62), hWnd, DialogProc);
		ShowWindow(g_hDlg, SW_SHOW);
		SetWindowPos(g_hDlg, HWND_TOP, 650, 80, 0, 0, SWP_NOSIZE);
		return 0;
	}
	case WM_TIMER:
	{
		if (wParam == TIMER_MOVE_PATH)
		{
			if (g_moveMode == 1)
			{
				g_offsetX += 4;
				if (g_offsetX > 120) g_offsetX = -120;
			}
			else if (g_moveMode == 2)
			{
				g_offsetY += 3;
				if (g_offsetY > 90) g_offsetY = -90;
			}

			InvalidateRect(hWnd, NULL, FALSE);
		}
		else if (wParam == TIMER_CIRCLE)
		{
			g_circleIndex++;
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
		int centerX = width / 2;
		int centerY = height / 2;

		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, width, height);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		FillRect(memDC, &client, (HBRUSH)GetStockObject(WHITE_BRUSH));

		HPEN axisPen = CreatePen(PS_SOLID, 1, RGB(140, 140, 140));
		HPEN oldPen = (HPEN)SelectObject(memDC, axisPen);
		MoveToEx(memDC, 0, centerY, NULL);
		LineTo(memDC, width, centerY);
		MoveToEx(memDC, centerX, 0, NULL);
		LineTo(memDC, centerX, height);
		SelectObject(memDC, oldPen);
		DeleteObject(axisPen);

		vector<POINT> path;

		if (g_curve == CurveSin)
		{
			for (int x = -330; x <= 330; x += 4)
			{
				double y = sin((x + 330) * PI / 70.0) * 70.0;
				path.push_back({ centerX + x + g_offsetX, centerY - (int)y + g_offsetY });
			}
		}
		else if (g_curve == CurveHalfCircle)
		{
			int radius = 55;
			for (int part = 0; part < 4; part++)
			{
				for (int degree = 0; degree <= 180; degree += 4)
				{
					double rad = degree * PI / 180.0;
					double x = -300 + part * radius * 2 + radius - cos(rad) * radius;
					double y = sin(rad) * radius;
					path.push_back({ centerX + (int)x + g_offsetX, centerY - (int)y + g_offsetY });
				}
			}
		}
		else if (g_curve == CurveSpring)
		{
			int radius = 50;
			for (int degree = 0; degree <= 1440; degree += 5)
			{
				double rad = degree * PI / 180.0;
				double x = -300 + degree * 0.55 + cos(rad) * radius;
				double y = sin(rad) * radius;
				path.push_back({ centerX + (int)x + g_offsetX, centerY - (int)y + g_offsetY });
			}
		}
		else
		{
			int x = -300;
			int y = 90;
			path.push_back({ centerX + x + g_offsetX, centerY - y + g_offsetY });

			for (int i = 0; i < 8; i++)
			{
				x += 75;
				path.push_back({ centerX + x + g_offsetX, centerY - y + g_offsetY });
				y -= 35;
				path.push_back({ centerX + x + g_offsetX, centerY - y + g_offsetY });
			}
		}

		int r = 0;
		int g = 0;
		int b = 0;

		if (g_hDlg == NULL || IsDlgButtonChecked(g_hDlg, IDC_COLOR_CYAN) == BST_CHECKED)
		{
			g = 255;
			b = 255;
		}
		if (g_hDlg != NULL && IsDlgButtonChecked(g_hDlg, IDC_COLOR_MAGENTA) == BST_CHECKED)
		{
			r = 255;
			b = 255;
		}
		if (g_hDlg != NULL && IsDlgButtonChecked(g_hDlg, IDC_COLOR_YELLOW) == BST_CHECKED)
		{
			r = 255;
			g = 255;
		}
		if (g_hDlg != NULL && IsDlgButtonChecked(g_hDlg, IDC_COLOR_REVERSE) == BST_CHECKED)
		{
			r = 255 - r;
			g = 255 - g;
			b = 255 - b;
		}

		COLORREF lineColor = RGB(r, g, b);

		if (path.size() >= 2)
		{
			HPEN pathPen = CreatePen(PS_SOLID, 2, lineColor);
			oldPen = (HPEN)SelectObject(memDC, pathPen);

			MoveToEx(memDC, path[0].x, path[0].y, NULL);
			for (int i = 1; i < (int)path.size(); i++)
			{
				LineTo(memDC, path[i].x, path[i].y);
			}

			SelectObject(memDC, oldPen);
			DeleteObject(pathPen);
		}

		if (g_circleMove && !path.empty())
		{
			if (g_circleIndex >= (int)path.size()) g_circleIndex = 0;

			POINT pt = path[g_circleIndex];
			HBRUSH circleBrush = CreateSolidBrush(RGB(255, 255, 255));
			HBRUSH oldBrush = (HBRUSH)SelectObject(memDC, circleBrush);
			HPEN circlePen = CreatePen(PS_SOLID, 2, lineColor);
			oldPen = (HPEN)SelectObject(memDC, circlePen);

			Ellipse(memDC, pt.x - 32, pt.y - 32, pt.x + 32, pt.y + 32);
			SetBkMode(memDC, TRANSPARENT);
			SetTextColor(memDC, lineColor);
			TextOut(memDC, pt.x - 32, pt.y - 7, L"It's moving", lstrlen(L"It's moving"));

			wchar_t text[80];
			wsprintf(text, L"mX : %d, mY : %d", pt.x, pt.y);
			SetTextColor(memDC, RGB(0, 0, 0));
			TextOut(memDC, 10, 10, text, lstrlen(text));

			SelectObject(memDC, oldPen);
			SelectObject(memDC, oldBrush);
			DeleteObject(circlePen);
			DeleteObject(circleBrush);
		}

		BitBlt(hDC, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

		SelectObject(memDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_DESTROY:
	{
		KillTimer(hWnd, TIMER_MOVE_PATH);
		KillTimer(hWnd, TIMER_CIRCLE);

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
