#include <windows.h>
#include <winuser.h>
#include <random>
#include "resource2.h"

using namespace std;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Window Class Name";
LPCTSTR lpszWindowName = L"4-3";

random_device rd;
mt19937 gen(rd());
uniform_int_distribution uic(0, 255);
uniform_int_distribution<int> uin(0, 1);
const int maxX = 10;
const int maxY = 3;
const int margin = 20;
const int radius = 10;

enum Direct {
	LEFT,
	RIGHT
};

struct Brick {
	RECT rt;
	COLORREF color;
	bool active = false;
	bool falling = false;
	Direct direct;
};
struct Bar {
	int posX;
	int posY;
	COLORREF color;
	RECT rt;
};
struct Ball {
	int centerX;
	int centerY;
	RECT rt;
	COLORREF color;
};

COLORREF MakeRandomColor() {
	return RGB(uic(gen), uic(gen), uic(gen));
}

void Time_Set(int hour, int minute, int second)
{
	if (second > 60)
	{
		second = 0;
		++minute;
	}
	if (minute > 60)
	{
		minute = 0;
		++hour;
	}
	if (hour > 24)
	{
		hour = 0;
		minute = 0;
		second = 0;
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam) {
	HDC hDC, mDC;
	HBITMAP hBitmap;
	SYSTEMTIME curTime;
	static TCHAR localTime[100];
	static TCHAR gameTime[100];
	static TCHAR brickText[100];
	static Brick brick[maxY][maxX]{};
	static Bar bar{};
	static Ball ball{};
	static int ballDX = 5;
	static int ballDY = 5; // 처음엔 위로
	static int half{};
	static int brickSize{};
	static int leftIdx[maxY]{};
	static int rightIdx[maxY]{};
	static int speed = 50;
	static int brickCount{};
	static ULONGLONG playTime = 0;
	static ULONGLONG lastTick = 0;
	static bool gameRunning = false;
	static bool print_text = false;
	static bool escapeloop = false;
	static bool dragMouse = false;
	static bool pause = false;
	switch (iMessage) {
	case WM_CREATE:
	{
		RECT rect;
		GetClientRect(hWnd, &rect);
		brickSize = (rect.right - rect.left - margin * 2) / maxX;
		half = brickSize / 3;
		// 벽돌 세팅
		for (int y = 0; y < 3; ++y) {
			COLORREF color = MakeRandomColor();
			int num = uin(gen);
			for (int x = 0; x < maxX; ++x) {
				brick[y][x].rt.left = margin + x * brickSize;
				brick[y][x].rt.right = brick[y][x].rt.left + brickSize;
				brick[y][x].rt.top = margin + y * half;
				brick[y][x].rt.bottom = brick[y][x].rt.top + half;
				brick[y][x].color = color;
				brick[y][x].direct = (Direct)num;
			}
		}

		// 바 그리기
		bar.posX = (rect.right - rect.left - margin * 2) / 2;
		bar.posY = rect.bottom - brickSize;
		bar.rt.left = bar.posX - brickSize;
		bar.rt.right = bar.posX + brickSize;
		bar.rt.top = bar.posY - half;
		bar.rt.bottom = bar.posY + half;
		bar.color = MakeRandomColor();

		//공 그리기
		ball.centerX = bar.posX;
		ball.centerY = bar.posY - brickSize;
		ball.rt.left = ball.centerX - radius;
		ball.rt.right = ball.centerX + radius;
		ball.rt.top = ball.centerY - radius;
		ball.rt.bottom = ball.centerY + radius;
		ball.color = MakeRandomColor();

		for (int y = 0; y < maxY; ++y) {
			leftIdx[y] = 0;
			rightIdx[y] = maxX - 1;
		}


		break;
	}
	case WM_CHAR:
	{
		switch (wParam)
		{
		case 's':
		{
			gameRunning = true;
			pause = false;
			print_text = false;

			lastTick = GetTickCount64();

			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case 'r':
		{
			RECT rect;
			GetClientRect(hWnd, &rect);
			brickSize = (rect.right - rect.left - margin * 2) / maxX;
			half = brickSize / 3;
			brickCount = 0;
			// 벽돌 세팅
			for (int y = 0; y < 3; ++y) {
				COLORREF color = MakeRandomColor();
				int num = uin(gen);
				for (int x = 0; x < maxX; ++x) {
					brick[y][x].rt.left = margin + x * brickSize;
					brick[y][x].rt.right = brick[y][x].rt.left + brickSize;
					brick[y][x].rt.top = margin + y * half;
					brick[y][x].rt.bottom = brick[y][x].rt.top + half;
					brick[y][x].color = color;
					brick[y][x].direct = (Direct)num;
					brick[y][x].active = false;
					brick[y][x].falling = false;
				}
			}

			// 바 그리기
			bar.posX = (rect.right - rect.left - margin * 2) / 2;
			bar.posY = rect.bottom - brickSize;
			bar.rt.left = bar.posX - brickSize;
			bar.rt.right = bar.posX + brickSize;
			bar.rt.top = bar.posY - half;
			bar.rt.bottom = bar.posY + half;
			bar.color = MakeRandomColor();

			//공 그리기
			ball.centerX = bar.posX;
			ball.centerY = bar.posY - brickSize;
			ball.rt.left = ball.centerX - radius;
			ball.rt.right = ball.centerX + radius;
			ball.rt.top = ball.centerY - radius;
			ball.rt.bottom = ball.centerY + radius;
			ball.color = MakeRandomColor();

			if (ballDY != 5) { ballDY = 5; }

			for (int y = 0; y < maxY; ++y) {
				leftIdx[y] = 0;
				rightIdx[y] = maxX - 1;
			}

			speed = 50;

			escapeloop = false;
			dragMouse = false;
			pause = false;

			playTime = 0;
			lastTick = 0;
			gameRunning = false;
			print_text = false;

			wsprintf(gameTime, TEXT("Local TIme: 00 : 00 : 00"));
			wsprintf(brickText, TEXT(" "));

			KillTimer(hWnd, 1);
			break;
		}
		case 't':
		{
			print_text = true;
			break;
		}
		case 'p':
		{
			pause = !pause;
			if (pause)
			{
				KillTimer(hWnd, 1);
				wsprintf(brickText, TEXT("Brick: %d"), brickCount);
			}
			else
			{
				SetTimer(hWnd, 1, speed, NULL);
				lastTick = GetTickCount64();
			}
			break;
		}
		case 'q':
		{
			DestroyWindow(hWnd);
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case ID_START:
		{
			gameRunning = true;
			pause = false;
			print_text = false;

			lastTick = GetTickCount64();

			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case ID_PAUSE_PAUSE:
		{
			pause = !pause;
			if (pause)
			{
				KillTimer(hWnd, 1);
				wsprintf(brickText, TEXT("Brick: %d"), brickCount);
			}
			break;
		}
		case ID_PAUSE_RESTART:
		{
			pause = !pause;
			if(!pause)
			{
				SetTimer(hWnd, 1, speed, NULL);
				lastTick = GetTickCount64();		
			}
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case ID_TIME:
		{
			print_text = true;
			break;
		}
		case ID_RESET:
		{
			RECT rect;
			GetClientRect(hWnd, &rect);
			brickSize = (rect.right - rect.left - margin * 2) / maxX;
			half = brickSize / 3;
			brickCount = 0;
			// 벽돌 세팅
			for (int y = 0; y < 3; ++y) {
				COLORREF color = MakeRandomColor();
				int num = uin(gen);
				for (int x = 0; x < maxX; ++x) {
					brick[y][x].rt.left = margin + x * brickSize;
					brick[y][x].rt.right = brick[y][x].rt.left + brickSize;
					brick[y][x].rt.top = margin + y * half;
					brick[y][x].rt.bottom = brick[y][x].rt.top + half;
					brick[y][x].color = color;
					brick[y][x].direct = (Direct)num;
					brick[y][x].active = false;
					brick[y][x].falling = false;
				}
			}

			// 바 그리기
			bar.posX = (rect.right - rect.left - margin * 2) / 2;
			bar.posY = rect.bottom - brickSize;
			bar.rt.left = bar.posX - brickSize;
			bar.rt.right = bar.posX + brickSize;
			bar.rt.top = bar.posY - half;
			bar.rt.bottom = bar.posY + half;
			bar.color = MakeRandomColor();

			//공 그리기
			ball.centerX = bar.posX;
			ball.centerY = bar.posY - brickSize;
			ball.rt.left = ball.centerX - radius;
			ball.rt.right = ball.centerX + radius;
			ball.rt.top = ball.centerY - radius;
			ball.rt.bottom = ball.centerY + radius;
			ball.color = MakeRandomColor();

			if (ballDY != 5) { ballDY = 5; }

			for (int y = 0; y < maxY; ++y) {
				leftIdx[y] = 0;
				rightIdx[y] = maxX - 1;
			}

			speed = 50;

			escapeloop = false;
			dragMouse = false;
			pause = false;

			playTime = 0;
			lastTick = 0;
			gameRunning = false;
			print_text = false;

			wsprintf(gameTime, TEXT("Local TIme: 00 : 00 : 00"));
			wsprintf(brickText, TEXT(" "));

			KillTimer(hWnd, 1);
			break;
		}
		case ID_PLUS_PLUS:
		{
			speed -= 10;
			if (speed < 10) { speed = 10; }
			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case ID_PLUS_MINUS:
		{
			speed += 10;
			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case ID_QUIT:
		{
			DestroyWindow(hWnd);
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
			speed -= 10;
			if (speed < 10) { speed = 10; }
			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		case VK_OEM_MINUS:
		{
			speed += 10;
			SetTimer(hWnd, 1, speed, NULL);
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONDOWN:
	{
		int mx = LOWORD(lParam);
		int my = HIWORD(lParam);
		POINT pt{ mx, my };
		if (PtInRect(&bar.rt, pt)) {
			dragMouse = true;
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONUP:
	{
		dragMouse = false;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_MOUSEMOVE:
	{
		if (dragMouse) {
			int mx = LOWORD(lParam);
			POINT pt{ mx, bar.posY };
			if (PtInRect(&bar.rt, pt))
			{
				bar.posX = mx;
				bar.rt.left = bar.posX - brickSize;
				bar.rt.right = bar.posX + brickSize;
				bar.rt.top = bar.posY - half;
				bar.rt.bottom = bar.posY + half;
			}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_TIMER:
	{
		RECT rect, intersect;
		GetClientRect(hWnd, &rect);
		escapeloop = false;
		// 벽돌 움직이기
		for (int y = 0; y < maxY; ++y) {
			if (brick[y][leftIdx[y]].direct == LEFT)
			{
				if (brick[y][leftIdx[y]].rt.left >= rect.left)
				{
					for (int x = 0; x < maxX; ++x)
					{
						if (!brick[y][x].falling) {
							brick[y][x].rt.left -= 5;
							brick[y][x].rt.right -= 5;
						}
						else continue;
					}
				}
				else
				{
					for (int i = 0; i < maxX; ++i) {
						brick[y][i].direct = RIGHT;
					}
				}
			}
			else if (brick[y][rightIdx[y]].direct == RIGHT)
			{
				if (brick[y][rightIdx[y]].rt.right <= rect.right)
				{
					for (int x = 0; x < maxX; ++x)
					{
						if (!brick[y][x].falling) {
							brick[y][x].rt.left += 5;
							brick[y][x].rt.right += 5;
						}
						else continue;
					}
				}
				else
				{
					for (int i = 0; i < maxX; ++i) {
						brick[y][i].direct = LEFT;
					}
				}
			}
		}

		// 다음 위치 미리 계산
		int nextX = ball.centerX + ballDX;
		int nextY = ball.centerY + ballDY;
		RECT nextBall = { nextX - radius, nextY - radius, nextX + radius, nextY + radius };

		// 벽 충돌 검사
		if (nextBall.left <= 0 || nextBall.right >= rect.right) { ballDX = -ballDX; }
		if (nextBall.top <= 0) { ballDY = -ballDY; }
		// 공 범위 벗어남
		if (nextBall.bottom >= rect.bottom)
		{
			ball.centerX = (bar.rt.right + bar.rt.left) / 2;
			ball.centerY = bar.rt.top - radius * 4;
			ball.rt.left = ball.centerX - radius;
			ball.rt.right = ball.centerX + radius;
			ball.rt.top = ball.centerY - radius;
			ball.rt.bottom = ball.centerY + radius;
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}

		// 바 충돌 검사
		if (IntersectRect(&intersect, &nextBall, &bar.rt))
		{
			ballDY = -abs(ballDY);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}


		// 벽돌 충돌 검사
		bool hitBrick = false;

		for (int y = 0; y < maxY; ++y) {
			for (int x = 0; x < maxX; ++x) {
				if (IntersectRect(&intersect, &nextBall, &brick[y][x].rt) && brick[y][x].falling == false) {

					brick[y][x].active = true;
					brick[y][x].falling = true;
					hitBrick = true;

					if (x == leftIdx[y])
					{
						while (leftIdx[y] < maxX && brick[y][leftIdx[y]].falling) {
							++leftIdx[y];
						}
					}
					else if (x == rightIdx[y])
					{
						while (rightIdx[y] >= 0 && brick[y][rightIdx[y]].falling) {
							--rightIdx[y];
						}
					}
					COLORREF color = MakeRandomColor();
					for (int i = 0; i < maxX; ++i) {
						brick[y][i].color = color;
					}
				}
			}
		}
		// 벽돌을 맞췄다는 사건은 1번만 일어나기 때문
		if (hitBrick) {
			ballDY = -ballDY;
		}
		// 벽돌 떨어지기
		for (int y = 0; y < maxY; ++y) {
			for (int x = 0; x < maxX; ++x) {
				if (brick[y][x].falling)
				{
					if (brick[y][x].rt.top > rect.bottom)
					{
						brick[y][x].falling = false;
						brick[y][x].active = false;
						++brickCount;
					}
					brick[y][x].color = MakeRandomColor();
					brick[y][x].rt.top += 5;
					brick[y][x].rt.bottom += 5;

				}
			}
		}

		// 검사 후 실제 이동
		ball.centerX += ballDX;
		ball.centerY += ballDY;
		ball.rt.left = ball.centerX - radius;
		ball.rt.right = ball.centerX + radius;
		ball.rt.top = ball.centerY - radius;
		ball.rt.bottom = ball.centerY + radius;

		if (gameRunning && !pause)
		{
			ULONGLONG now = GetTickCount64();
			GetLocalTime(&curTime);
			playTime += now - lastTick;
			lastTick = now;

			int totalSec = (int)(playTime / 1000);
			int hour = totalSec / 3600;
			int min = (totalSec / 60) % 60;
			int sec = totalSec % 60;

			wsprintf(localTime, TEXT("System Time: %d %d %d"), curTime.wHour, curTime.wMinute, curTime.wSecond);
			wsprintf(gameTime, TEXT("Play Time: %d : %d : %d"), hour, min, sec);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HBRUSH brickBrush, oldBrickBrush;
		RECT rect;
		GetClientRect(hWnd, &rect);

		hDC = BeginPaint(hWnd, &ps);
		mDC = CreateCompatibleDC(hDC);
		hBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
		SelectObject(mDC, (HBITMAP)hBitmap);
		// 배경 흰색으로
		HBRUSH whiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
		FillRect(mDC, &rect, whiteBrush);  // 추가
		// 벽돌 그리기
		for (int i = 0; i < maxY; ++i) {
			for (int k = 0; k < maxX; ++k) {
				brickBrush = CreateSolidBrush(brick[i][k].color);
				oldBrickBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)brickBrush);
				Rectangle(mDC, brick[i][k].rt.left, brick[i][k].rt.top
					, brick[i][k].rt.right, brick[i][k].rt.bottom);
				SelectObject(mDC, oldBrickBrush);
				DeleteObject(brickBrush);

			}
		}

		// 바 그리기
		HBRUSH barBrush, oldBarBrush;
		barBrush = CreateSolidBrush(bar.color);
		oldBarBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)barBrush);

		Rectangle(mDC, bar.rt.left, bar.rt.top, bar.rt.right, bar.rt.bottom);

		SelectObject(mDC, oldBarBrush);
		DeleteObject(barBrush);


		// 공 그리기
		HBRUSH ballBrush, oldBallBrush;
		ballBrush = CreateSolidBrush(ball.color);
		oldBallBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)ballBrush);

		Ellipse(mDC, ball.rt.left, ball.rt.top, ball.rt.right, ball.rt.bottom);

		SelectObject(mDC, oldBallBrush);
		DeleteObject(ballBrush);

		if (print_text)
		{
			TextOut(mDC, rect.left, rect.bottom - (margin * 3), localTime, lstrlen(localTime));
			TextOut(mDC, rect.left, rect.bottom - margin, gameTime, lstrlen(gameTime));
		}

		if (pause)
		{
			TextOut(mDC, (rect.right + rect.left) / 2, (rect.bottom + rect.top) / 2,
				brickText, lstrlen(brickText));
		}

		BitBlt(hDC, 0, 0, rect.right, rect.bottom, mDC, 0, 0, SRCCOPY);
		DeleteDC(mDC);
		DeleteObject(hBitmap);
		EndPaint(hWnd, &ps);
		return 0;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		return 0;
	}
	}
	return(DefWindowProc(hWnd, iMessage, wParam, lParam));
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam,
	int nCmdShow) {
	HWND hWnd;
	MSG Message;
	WNDCLASSEX WndClass;
	g_hInst = hInstance;

	WndClass.cbSize = sizeof(WNDCLASSEX);
	WndClass.style = CS_HREDRAW | CS_VREDRAW;
	WndClass.lpfnWndProc = (WNDPROC)WndProc;
	WndClass.cbClsExtra = 0;
	WndClass.cbWndExtra = 0;
	WndClass.hInstance = hInstance;
	WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	WndClass.lpszMenuName = MAKEINTRESOURCE(IDR_MENU1);
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	RegisterClassEx(&WndClass);

	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 0, 0, 800, 600, NULL, (HMENU)NULL, hInstance, NULL);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	while (GetMessage(&Message, NULL, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
	return (int)Message.wParam;

}
