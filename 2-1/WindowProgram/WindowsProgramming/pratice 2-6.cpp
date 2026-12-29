#include <windows.h>
#include <random>
#include <tchar.h>

std::random_device rd;
std::mt19937 gen(rd());

std::uniform_int_distribution uidX(0, 600);
std::uniform_int_distribution uidY(0, 400);
std::uniform_int_distribution uidN(0, 200);
std::uniform_int_distribution uidCnt(5, 20);
std::uniform_int_distribution ucd(0, 255);

const int inputX = 650;
const int inputY = 500;
const int arrSize = 10;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";
//색깔
COLORREF rndColor() {
	return RGB(ucd(gen), ucd(gen), ucd(gen));
}

COLORREF colorChange(HDC hDC, COLORREF color) {
	return SetTextColor(hDC, color);
}

COLORREF bkChange(HDC hDC, COLORREF color) {
	return SetBkColor(hDC, color);
}
//구조체
struct RectNum {
	bool check = false;
	TCHAR str[100];
	TCHAR numStr[20];
	COLORREF textColor{};
	COLORREF bkColor{};
	int coorX;
	int coorY;
	int num;
	int count;

};
//함수
void repeatPrint(HDC hDC, TCHAR str[], int count, int x, int y, 
	COLORREF bkColor, COLORREF textColor) {
	SIZE sz{};
	int drawY = y;
	GetTextExtentPoint32(hDC, str, lstrlen(str), &sz);
	colorChange(hDC, textColor);
	bkChange(hDC, bkColor);
	for (int cols = 0; cols < count; ++cols) {
		int drawX = x;
		for (int rows = 0; rows < count; ++rows) {
			TextOut(hDC, drawX + rows * sz.cx, drawY + cols * sz.cy, str, lstrlen(str));

		}
	}

}

void rectSet(RectNum rect[], int& x, int& y, int& num, int& count, int& arrCnt,
	COLORREF& bkColor, COLORREF& textColor) {
	x = uidX(gen);
	y = uidY(gen);
	num = uidN(gen);
	count = uidCnt(gen);
	bkColor = rndColor();
	textColor = rndColor();

	wsprintf(rect[arrCnt].str, _T("%d %d %d %d"), x, y, num, count);
	wsprintf(rect[arrCnt].numStr, _T("%d"), num);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
//메인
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
		100, 100, 800, 600,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return 0;
}
RectNum rect[arrSize]{};
int arrCnt = 0;
// 프로시저
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;


	switch (msg) {
	case WM_CREATE: {

		rectSet(rect, rect[arrCnt].coorX, rect[arrCnt].coorY,
			rect[arrCnt].num, rect[arrCnt].count, arrCnt, 
			rect[arrCnt].bkColor, rect[arrCnt].textColor);
		break;
	}
	case WM_CHAR: {
		if (wParam == 'a') {
			for (int i = 0; i < arrCnt; ++i) {
				rect[i].check = true;
			}
		}
		else if (wParam == 'r') {
			for (int i = 0; i < arrCnt; ++i) {
				memset(rect, NULL, sizeof(rect));
			}
			arrCnt = 0;
			rectSet(rect, rect[arrCnt].coorX, rect[arrCnt].coorY,
				rect[arrCnt].num, rect[arrCnt].count, arrCnt,
				rect[arrCnt].bkColor, rect[arrCnt].textColor);
		}
		else if (wParam == 'q') {
			PostQuitMessage(0);
			return 0;
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			if (arrCnt < arrSize-1) {
				++arrCnt;
				rectSet(rect, rect[arrCnt].coorX, rect[arrCnt].coorY,
					rect[arrCnt].num, rect[arrCnt].count, arrCnt,
					rect[arrCnt].bkColor, rect[arrCnt].textColor);
				for (int i = 0; i < arrCnt; ++i) {
					rect[i].check = false;
				}
			}
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		TextOut(hDC, inputX, inputY, rect[arrCnt].str, lstrlen(rect[arrCnt].str));
		for (int i = 0; i < arrCnt; ++i) {
			if (rect[i].check) {
				repeatPrint(hDC, rect[i].numStr, rect[i].count,
					rect[i].coorX, rect[i].coorY,
					rect[i].bkColor, rect[i].textColor);
			}
		}
		repeatPrint(hDC, rect[arrCnt].numStr, rect[arrCnt].count,
			rect[arrCnt].coorX, rect[arrCnt].coorY,
			rect[arrCnt].bkColor, rect[arrCnt].textColor);

		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		return 0;
	}
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}