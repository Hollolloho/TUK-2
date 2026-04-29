#include <windows.h>
#include <winuser.h>
#include <random>

using namespace std;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Window Class Name";
LPCTSTR lpszWindowName = L"4-3";

random_device rd;
mt19937 gen(rd());
uniform_int_distribution uic(0, 255);

const int maxX = 10;
const int maxY = 3;
const int margin = 20;
const int radius = 10;

struct Brick {
	RECT rt;
	COLORREF color;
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
	WndClass.lpszMenuName = NULL;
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

LRESULT CALLBACK WndProc(HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam) {
	HDC hDC, mDC;
	HBITMAP hBitmap;
	static Brick brick[maxY][maxX]{};
	static Bar bar{};
	static Ball ball{};
	static bool dragMouse = false;
	static bool firstStart = true;
	static int ballDX = 5;
	static int ballDY = 5; // 처음엔 위로
	switch (iMessage) {
	case WM_CREATE:
	{
		RECT rect;
		GetClientRect(hWnd, &rect);
		int brickSize = (rect.right - rect.left - margin * 2) / maxX;
		int half = brickSize / 2;
		// 벽돌 세팅
		for (int y = 0; y < 3; ++y) {
			COLORREF color = MakeRandomColor();
			for (int x = 0; x < maxX; ++x) {
				brick[y][x].rt.left = margin + x * brickSize;
				brick[y][x].rt.right = brick[y][x].rt.left + brickSize;
				brick[y][x].rt.top = margin + y * half;
				brick[y][x].rt.bottom = brick[y][x].rt.top + half;
				brick[y][x].color = color;
			}
		}

		// 바 그리기
		bar.posX = (rect.right - rect.left - margin * 2) / 2;
		bar.posY = rect.bottom - brickSize;
		bar.rt.left = bar.posX - brickSize;
		bar.rt.right = bar.posX + brickSize;
		bar.rt.top = bar.posY - half;
		bar.rt.bottom = bar.rt.top + half;
		bar.color = MakeRandomColor();

		//공 그리기
		ball.centerX = bar.posX;
		ball.centerY = bar.posY - brickSize;
		ball.rt.left = ball.centerX - radius;
		ball.rt.right = ball.centerX + radius;
		ball.rt.top = ball.centerY - radius;
		ball.rt.bottom = ball.centerY + radius;
		ball.color = MakeRandomColor();
		break;
	}
	case WM_CHAR:
	{
		switch (wParam) 
		{
		case 's':
		{
			SetTimer(hWnd, 1, 50, NULL);
		}
		}
	InvalidateRect(hWnd, NULL, FALSE);
	break;
	}
	case WM_TIMER:
	{
		RECT rect, intersect;
		GetClientRect(hWnd, &rect);
			// 다음 위치 미리 계산
			int nextX = ball.centerX + ballDX;
			int nextY = ball.centerY + ballDY;
			RECT nextBall = { nextX - radius, nextY - radius, nextX + radius, nextY + radius };

			// 벽 충돌 검사
			if (nextBall.left <= 0 || nextBall.right >= rect.right) { ballDX = -ballDX; }
			if (nextBall.top <= 0) { ballDY = -ballDY; }

			// 바 충돌 검사
			if (IntersectRect(&intersect, &nextBall, &bar.rt))
				ballDY = -abs(ballDY);

			// 벽돌 충돌 검사
			for (int y = 0; y < maxY; ++y) {
				for (int x = 0; x < maxX; ++x) {
					if (IntersectRect(&intersect, &nextBall, &brick[y][x].rt)) {
						ballDY = -ballDY;
						SetRectEmpty(&brick[y][x].rt);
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
			brickBrush = CreateSolidBrush(brick[i][0].color);
			oldBrickBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)brickBrush);
			for (int k = 0; k < maxX; ++k) {
				Rectangle(mDC, brick[i][k].rt.left, brick[i][k].rt.top
					, brick[i][k].rt.right, brick[i][k].rt.bottom);
			}
		}
		SelectObject(mDC, oldBrickBrush);
		DeleteObject(brickBrush);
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
