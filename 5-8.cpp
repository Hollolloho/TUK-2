#include <windows.h>
#include <tchar.h>
#include <iostream>
#include <cmath>
#include <random>
#include <atlimage.h>
#include "resource4.h"

int winx(1000 + 16);
int winy(800 + 39); // 메뉴바 포함시 59 

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> randmove(1, 4);
std::uniform_int_distribution<int> randxy(1, 49);
std::uniform_int_distribution<int> randxy1(0, 1000);

HBITMAP background;
int backHeight, backWidth, backCount;

HBITMAP ChaBit[6];
int ChaHeight, ChaWidth, ChaCount;
COLORREF ChaTransparent[6];
HBITMAP pacBit[7];
int pacHeight, pacWidth, pacCount;
COLORREF pacTransparent[7];

int size{ 40 };
bool rbset{ false }; // 반전 


RECT rect1;  // 사각형 좌표 
bool rectSet{ false };

struct CHA
{
	int x{};
	int y{ 30 };
	int speed{};
	bool ani{ false }; // true - 사각형 안이라 다른 애니메이션 
	int moveY{ };
	bool anoth{ false };
};

CHA cha[40];
CHA tempcha[40];

COLORREF GetBitmapTransparentColor(HBITMAP bitmap)
{
	HDC hDC = CreateCompatibleDC(NULL);
	HBITMAP oldBitmap = (HBITMAP)SelectObject(hDC, bitmap);
	COLORREF color = GetPixel(hDC, 0, 0);

	SelectObject(hDC, oldBitmap);
	DeleteDC(hDC);
	return color;
}

void set()
{
	rectSet = false;
	rect1 = {};
	for (int i(0); i < 40; ++i)
	{
		while (true)
		{
			bool cc{ false };
			cha[i].x = randxy1(gen);
			//cha[i].x = randxy(gen) * 20;
			if (i != 0)
			{
				for (int j(0); j < i; ++j)
				{
					if (cha[i].x == cha[j].x)
						cc = true;
				}
			}

			if (cc == false)
				break;
		}
		cha[i].speed = randmove(gen);
		cha[i].moveY = randmove(gen);
		cha[i].y = 30;
		cha[i].anoth = false;
	}
}

void move(int spd)
{
	for (int i(0); i < 40; ++i)
	{
		if (cha[i].speed == spd)
		{

			POINT pt = { cha[i].x, cha[i].y };

			if (PtInRect(&rect1, pt))
			{


				if (cha[i].y >= rect1.bottom - 20)
					cha[i].y = rect1.bottom - 20;
				else
					cha[i].y += cha[i].moveY;

				cha[i].ani = true;

			}
			else
			{
				cha[i].y += cha[i].moveY;
				cha[i].ani = false;
			}
			if (cha[i].y + 20 > winy)
				cha[i].y = 40;
		}
	}
}

void rectMove(int movex, int movey, const RECT& baseRect)
{
	for (int i(0); i < 40; ++i)
	{
		POINT pt = { tempcha[i].x, tempcha[i].y };

		if (PtInRect(&baseRect, pt))
		{
			cha[i].x = tempcha[i].x + movex;
			cha[i].y = tempcha[i].y + movey;
		}

	}
}

void rectCli()
{
	for (int i(0); i < 40; ++i)
	{
		POINT pt = { cha[i].x, cha[i].y };

		if (PtInRect(&rect1, pt))
		{
			if (rbset == true)
			{
				cha[i].anoth = false;
				//rbset = false;
			}
			else
			{
				cha[i].anoth = true;
				//rbset = true;
			}
		}

	}
}

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Window Class Name";
LPCTSTR lpszWindowName = L"windows program 1";

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstace, LPSTR IpszCmdParam, int nCmdShow)
{
	HWND hWnd;
	MSG Message;
	WNDCLASSEX WndClass;
	g_hInst = hInstance;

	WndClass.cbSize = sizeof(WndClass);
	WndClass.style = CS_HREDRAW | CS_VREDRAW;
	WndClass.lpfnWndProc = (WNDPROC)WndProc;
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

	hWnd = CreateWindow(lpszClass, lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		0, 0,
		winx, winy,
		NULL, (HMENU)NULL, hInstance, NULL);
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
	return static_cast<int>(Message.wParam);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	HDC hDC, mDC, bitDC;

	static POINT pt; // 마우스 위치
	static POINT temp; // 마우스 위치
	static bool Lmouse{ false };
	static bool Lmove{ false };

	static HBRUSH newBrush, oldBrush;
	static HPEN newPen, oldPen;

	HBITMAP hBitmap;
	HBITMAP oldBit[2];
	BITMAP bitSize;
	RECT rect;
	static RECT temp1;



	switch (iMessage)
	{
	case WM_CREATE:
		background = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP1));
		GetObject(background, sizeof(BITMAP), &bitSize);
		backWidth = bitSize.bmWidth; backHeight = bitSize.bmHeight;

		ChaBit[0] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP2));
		ChaBit[1] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP3));
		ChaBit[2] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP4));
		ChaBit[3] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP5));
		ChaBit[4] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP6));
		ChaBit[5] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP7));
		for (int i(0); i < 6; ++i)
		{
			ChaTransparent[i] = GetBitmapTransparentColor(ChaBit[i]);
		}

		GetObject(ChaBit[0], sizeof(BITMAP), &bitSize);
		ChaWidth = bitSize.bmWidth; ChaHeight = bitSize.bmHeight;

		pacBit[0] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP8));
		pacBit[1] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP9));
		pacBit[2] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP10));
		pacBit[3] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP11));
		pacBit[4] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP12));
		pacBit[5] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP13));
		pacBit[6] = LoadBitmap(g_hInst, MAKEINTRESOURCE(IDB_BITMAP14));
		for (int i(0); i < 7; ++i)
		{
			pacTransparent[i] = GetBitmapTransparentColor(pacBit[i]);
		}

		GetObject(pacBit[0], sizeof(BITMAP), &bitSize);
		pacWidth = bitSize.bmWidth; pacHeight = bitSize.bmHeight;

		set();

		break;

	case WM_ERASEBKGND:
	{
		return 1;
	}

	case WM_PAINT:
		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		bitDC = CreateCompatibleDC(mDC);

		GetClientRect(hWnd, &rect);
		hBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
		oldBit[0] = (HBITMAP)SelectObject(mDC, hBitmap);


		// 배경 
		oldBit[1] = (HBITMAP)SelectObject(bitDC, background);
		StretchBlt(mDC, 0, 0, rect.right, rect.bottom, bitDC, 0, 0, backWidth, backHeight, SRCCOPY);

		// 사각형 그리기 
		if (rectSet == true)
		{
			newPen = CreatePen(PS_SOLID, 5, RGB(255, 0, 0));
			oldPen = (HPEN)SelectObject(mDC, newPen); // (HPEN)으로 캐스팅 필수

			newBrush = (HBRUSH)GetStockObject(NULL_BRUSH); // (HBRUSH)으로 캐스팅 필수, 펜인 경우 (HPEN)으로
			oldBrush = (HBRUSH)SelectObject(mDC, newBrush);

			if (rbset == true)
			{
				RECT tmepa = { rect1.left, rect1.top, rect1.right, rect1.bottom };
				InvertRect(mDC, &tmepa);
			}
			else
				Rectangle(mDC, rect1.left, rect1.top, rect1.right, rect1.bottom); // 도형

			SelectObject(mDC, oldBrush);
			SelectObject(mDC, oldPen);
			DeleteObject(newPen);
		}

		for (int i(0); i < 40; ++i)
		{
			if (cha[i].ani == false) // 일반 애니
			{
				SelectObject(bitDC, ChaBit[ChaCount]);
				TransparentBlt(mDC, cha[i].x - size, cha[i].y - size, size, size, bitDC, 0, 0, ChaWidth, ChaHeight, ChaTransparent[ChaCount]);
			}
			else
			{
				SelectObject(bitDC, pacBit[pacCount]);

				TransparentBlt(mDC, cha[i].x - size, cha[i].y - size, size, size, bitDC, 0, 0, pacWidth, pacHeight, pacTransparent[pacCount]);
			}
		}

		BitBlt(hDC, 0, 0, rect.right, rect.bottom, mDC, 0, 0, SRCCOPY);

		SelectObject(bitDC, oldBit[1]);
		SelectObject(mDC, oldBit[0]);

		DeleteObject(hBitmap);

		DeleteDC(bitDC);
		DeleteDC(mDC);
		EndPaint(hWnd, &ps);
		break;



	case WM_CHAR:
		switch (wParam)
		{
		case 'p': case 'P': // 움직임 시작 
			SetTimer(hWnd, 1, 6, NULL); // 
			SetTimer(hWnd, 2, 10, NULL); // 배경
			SetTimer(hWnd, 3, 14, NULL); // 배경
			SetTimer(hWnd, 4, 18, NULL); // 배경
			SetTimer(hWnd, 5, 20, NULL); // 전체 애니메이션 회전 
			break;
		case 'd': case 'D': // 그려진 사각형 삭제 
			rectSet = false;
			rect1 = {};
			break;
		case 'r': case 'R': // 리셋 , 사각형 포함 
			KillTimer(hWnd, 1);
			KillTimer(hWnd, 2);
			KillTimer(hWnd, 3);
			KillTimer(hWnd, 4);
			KillTimer(hWnd, 5);
			set();
			rectSet = false;
			rbset = false;
			rect1 = {};
			break;
		case 'q': case 'Q':
			DestroyWindow(hWnd);
			break;
		}
		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_LBUTTONDOWN:
		pt.x = LOWORD(lParam); // 마우스 위치 x
		pt.y = HIWORD(lParam); // 마우스 위치 y


		if (rectSet == true)
		{
			if (PtInRect(&rect1, pt)) // 상자 안을 클릭한 경우 사각형과 애들 이동 
			{
				temp.x = pt.x;
				temp.y = pt.y;
				Lmove = true;
				temp1 = rect1;
				for (int i(0); i < 40; ++i)
				{
					tempcha[i] = cha[i];
				}

			}
			else
			{
				rectSet = false;
			}
		}
		else // 상자 이면 드래그로 상자 그리기 
		{
			Lmouse = true;
			rectSet = true;
			rect1.left = pt.x;
			rect1.top = pt.y;
		}
		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_MOUSEMOVE:
		pt.x = LOWORD(lParam); // 마우스 위치 x
		pt.y = HIWORD(lParam); // 마우스 위치 y

		if (Lmouse == true)
		{
			rect1.right = pt.x;
			rect1.bottom = pt.y;
		}

		if (Lmove == true)
		{
			int X{};
			int Y{};
			//X = temp.x - pt.x;
			X = pt.x - temp.x;
			//Y = temp.y - pt.y;
			Y = pt.y - temp.y;

			rectMove(X, Y, temp1);

			rect1.left = temp1.left + X;
			rect1.top = temp1.top + Y;
			rect1.right = temp1.right + X;
			rect1.bottom = temp1.bottom + Y;
		}
		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_LBUTTONUP:

		Lmouse = false;
		Lmove = false;
		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_RBUTTONDOWN: // 사각형 내부 선택시 반전 
		pt.x = LOWORD(lParam); // 마우스 위치 x
		pt.y = HIWORD(lParam); // 마우스 위치 y

		if (rectSet == true)
		{
			if (PtInRect(&rect1, pt)) // 상자 안을 클릭한 경우 반전 - 반전 bool
			{
				if (rbset == false)
					rbset = true;
				else
					rbset = false;
				rectCli();
			}
		}

		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_TIMER:
		switch (wParam)
		{
		case 1:
			move(1);
			break;
		case 2:
			move(2);
			break;
		case 3:
			move(3);
			break;
		case 4:
			move(4);
			break;
		case 5:
			++ChaCount;
			if (ChaCount > 5)
				ChaCount = 0;
			++pacCount;
			if (pacCount > 6)
				pacCount = 0;
			break;
		}
		InvalidateRect(hWnd, NULL, false);
		break;

	case WM_DESTROY:
		KillTimer(hWnd, 1);
		KillTimer(hWnd, 2);
		KillTimer(hWnd, 3);
		KillTimer(hWnd, 4);
		KillTimer(hWnd, 5);

		DeleteObject(background);
		for (int i(0); i < 6; ++i)
		{
			DeleteObject(ChaBit[i]);
		}

		for (int i(0); i < 7; ++i)
		{
			DeleteObject(pacBit[i]);
		}

		PostQuitMessage(0);
		return 0;
	}
	return (DefWindowProc(hWnd, iMessage, wParam, lParam));
}
