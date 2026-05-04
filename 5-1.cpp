#include <windows.h>
#include "5-1.h"


HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-1";

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static HBITMAP hBitmap;
	static RECT clientRt;
	static double scale{};
	static bool push_a;
	static bool push_one;
	static bool push_two;
	static bool push_four;
	static bool push_six;
	static bool push_r;
	switch (msg)
	{
	case WM_CREATE:
	{
		hBitmap = (HBITMAP)LoadImage(g_hInst, TEXT("cat.bmp"), IMAGE_BITMAP, 0, 0,
			LR_LOADFROMFILE | LR_CREATEDIBSECTION);
		GetClientRect(hWnd, &clientRt);

		push_a = false;
		push_one = false;
		push_two = false;
		push_four = false;
		push_six = false;
		push_r = false;
		scale = 1.0;
		break;
	}
	case WM_CHAR:
	{
		switch (wParam)
		{
		case 'a':
		{
			push_a = !push_a;
			push_one = false;
			push_two = false;
			push_four = false;
			push_six = false;
			push_r = false;
			break;
		}
		case '1':
		{
			push_one = true;
			push_a = false;
			push_two = false;
			push_four = false;
			push_six = false;
			push_r = false;
			break;
		}
		case '2':
		{
			push_two = true;
			push_a = false;
			push_one = false;
			push_four = false;
			push_six = false;
			push_r = false;
			break;
		}
		case '4':
		{
			push_four = true;
			push_a = false;
			push_one = false;
			push_two = false;
			push_six = false;
			push_r = false;
			break;
		}
		case '6':
		{
			push_six = true;
			push_a = false;
			push_one = false;
			push_two = false;
			push_four = false;
			push_r = false;
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_OEM_PLUS:
		{
			scale = scale * 1.1;
			break;
		}
		case VK_OEM_MINUS:
		{
			scale = scale * 0.9;
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		// 더블버퍼링
		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(
			hDC,
			rt.right - rt.left,
			rt.bottom - rt.top
		);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		// 배경 흰색으로 채우기
		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		if (hBitmap != NULL)
		{
			HDC hMemDC = CreateCompatibleDC(hDC);
			HBITMAP oldImageBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);
			SelectObject(hMemDC, hBitmap);
			BITMAP bitmapInfo{};
			GetObject(hBitmap, sizeof(BITMAP), &bitmapInfo);
			int drawW = (int)(bitmapInfo.bmWidth * scale);
			int drawH = (int)(bitmapInfo.bmHeight * scale);

			if (push_a)
			{
				StretchBlt(memDC, 0, 0, clientRt.right, clientRt.bottom,
					hMemDC, 0, 0, bitmapInfo.bmWidth, bitmapInfo.bmHeight, SRCCOPY);
			}
			else if (push_one)
			{
				StretchBlt(memDC, 0, 0,
					drawW, drawH,
					hMemDC, 0, 0,
					bitmapInfo.bmWidth,
					bitmapInfo.bmHeight,
					SRCCOPY
				);
			}
			else if (push_two)
			{
				int halfW = clientRt.right - clientRt.left;
				int height = clientRt.bottom - clientRt.top;

				for (int i = 0; i < 2; ++i) {
					StretchBlt(memDC, 
						halfW * i, 0,
						halfW * i + 1, height,
						hMemDC, 0, 0,
						bitmapInfo.bmWidth,
						bitmapInfo.bmHeight,
						SRCCOPY
					);
				}
			}
			else
			{
				StretchBlt(
					memDC,
					0, 0,
					drawW,
					drawH,
					hMemDC,
					0, 0,
					bitmapInfo.bmWidth,
					bitmapInfo.bmHeight,
					SRCCOPY
				);
			}
			SelectObject(hMemDC, oldImageBitmap);
			DeleteDC(hMemDC);
		}
		// 메모리 DC 내용을 실제 화면에 복사
		BitBlt(
			hDC,
			0, 0,
			rt.right - rt.left,
			rt.bottom - rt.top,
			memDC,
			0, 0,
			SRCCOPY
		);
		
		SelectObject(memDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		PostQuitMessage(0);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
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

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}