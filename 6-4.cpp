#include <windows.h>
#include "6-4.h"

HINSTANCE g_hInst;
HWND g_hWnd;
HWND g_hDlg;
LPCTSTR lpszClass = L"WindowProgramming64";
LPCTSTR lpszWindowName = L"Paint Window";

const int BOARD_LEFT = 20;
const int BOARD_TOP = 20;
const int CELL_SIZE = 10;
const int BOARD_COL = 50;
const int BOARD_ROW = 50;
const COLORREF EMPTY_COLOR = 0xFFFFFFFF;

COLORREF g_board[BOARD_ROW][BOARD_COL];
COLORREF g_currentColor = RGB(255, 0, 0);
bool g_drawMode = false;
bool g_mouseDown = false;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
	{
		CheckRadioButton(hDlg, IDC_COLOR_RED, IDC_COLOR_MAGENTA, IDC_COLOR_RED);
		return TRUE;
	}
	case WM_COMMAND:
	{
		int id = LOWORD(wParam);

		if (id == IDC_BTN_DRAW)
		if (id == IDC_BTN_DRAW)
		{
			g_drawMode = true;
		}
		else if (id == IDC_BTN_DELETE)
		{
			for (int y = 0; y < BOARD_ROW; y++)
			{
				for (int x = 0; x < BOARD_COL; x++)
				{
					g_board[y][x] = EMPTY_COLOR;
				}
			}
			InvalidateRect(g_hWnd, NULL, FALSE);
		}
		else if (id == IDC_BTN_QUIT)
		{
			DestroyWindow(g_hWnd);
		}
		else if (id >= IDC_COLOR_RED && id <= IDC_COLOR_MAGENTA)
		{
			if (id == IDC_COLOR_RED) g_currentColor = RGB(255, 0, 0);
			else if (id == IDC_COLOR_GREEN) g_currentColor = RGB(0, 180, 0);
			else if (id == IDC_COLOR_BLUE) g_currentColor = RGB(0, 0, 255);
			else if (id == IDC_COLOR_CYAN) g_currentColor = RGB(0, 200, 200);
			else if (id == IDC_COLOR_YELLOW) g_currentColor = RGB(220, 220, 0);
			else if (id == IDC_COLOR_MAGENTA) g_currentColor = RGB(220, 0, 220);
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

		for (int y = 0; y < BOARD_ROW; y++)
		{
			for (int x = 0; x < BOARD_COL; x++)
			{
				g_board[y][x] = EMPTY_COLOR;
			}
		}

		g_hDlg = CreateDialog(g_hInst, MAKEINTRESOURCE(IDD_DIALOG64), hWnd, DialogProc);
		ShowWindow(g_hDlg, SW_SHOW);
		SetWindowPos(g_hDlg, HWND_TOP, 580, 90, 0, 0, SWP_NOSIZE);
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		if (g_drawMode)
		{
			int mx = LOWORD(lParam);
			int my = HIWORD(lParam);
			int col = (mx - BOARD_LEFT) / CELL_SIZE;
			int row = (my - BOARD_TOP) / CELL_SIZE;

			if (mx >= BOARD_LEFT && my >= BOARD_TOP && col >= 0 && col < BOARD_COL && row >= 0 && row < BOARD_ROW)
			{
				SetCapture(hWnd);
				g_mouseDown = true;
				g_board[row][col] = g_currentColor;
				InvalidateRect(hWnd, NULL, FALSE);
			}
		}
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		if (g_drawMode && g_mouseDown)
		{
			int mx = LOWORD(lParam);
			int my = HIWORD(lParam);
			int col = (mx - BOARD_LEFT) / CELL_SIZE;
			int row = (my - BOARD_TOP) / CELL_SIZE;

			if (mx >= BOARD_LEFT && my >= BOARD_TOP && col >= 0 && col < BOARD_COL && row >= 0 && row < BOARD_ROW)
			{
				g_board[row][col] = g_currentColor;
				InvalidateRect(hWnd, NULL, FALSE);
			}
		}
		return 0;
	}
	case WM_LBUTTONUP:
	{
		if (g_mouseDown)
		{
			g_mouseDown = false;
			ReleaseCapture();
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

		FillRect(memDC, &client, (HBRUSH)GetStockObject(GRAY_BRUSH));

		RECT boardRect = {
			BOARD_LEFT,
			BOARD_TOP,
			BOARD_LEFT + BOARD_COL * CELL_SIZE,
			BOARD_TOP + BOARD_ROW * CELL_SIZE
		};
		FillRect(memDC, &boardRect, (HBRUSH)GetStockObject(WHITE_BRUSH));

		for (int y = 0; y < BOARD_ROW; y++)
		{
			for (int x = 0; x < BOARD_COL; x++)
			{
				RECT cell = {
					BOARD_LEFT + x * CELL_SIZE,
					BOARD_TOP + y * CELL_SIZE,
					BOARD_LEFT + (x + 1) * CELL_SIZE,
					BOARD_TOP + (y + 1) * CELL_SIZE
				};

				if (g_board[y][x] != EMPTY_COLOR)
				{
					HBRUSH brush = CreateSolidBrush(g_board[y][x]);
					FillRect(memDC, &cell, brush);
					DeleteObject(brush);
				}

				FrameRect(memDC, &cell, (HBRUSH)GetStockObject(BLACK_BRUSH));
			}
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
	WndClass.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
	WndClass.lpszMenuName = NULL;
	WndClass.lpszClassName = lpszClass;
	RegisterClass(&WndClass);

	HWND hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		80,
		80,
		760,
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
