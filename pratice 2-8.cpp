#include <windows.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";

const int maxLine = 10;
const int maxLength = 10;
const int baseX = 0;
const int baseY = 0;
const int lineHeight = 15;

struct NotePad {
	TCHAR pad[maxLine][maxLength];
	int line;
	int length;
};
struct CaretPos {
	int caretX;
	int caretY;
};

void EnterwParam(TCHAR str[][maxLength], WPARAM wParam, int line, int& length) {
	if (wParam < 32) return;
	str[line][length] = wParam;
	++length;
	str[line][length] = '\0';
}

void LengthReach(int& line, int& length, int& posX, int& posY) {
	++line;
	length = 0;
	posX = 0;
	posY = baseY + line * lineHeight;
}

void LineReach(int& line, int& length, int& posX, int& posY) {
	line = 0;
	length = 0;
	posX = baseX;
	posY = baseY + line * lineHeight;
}

void KeyEnter(int& line, int& length, int& posX, int& posY ) {
	++line;
	length = 0;
	posX = length;
	posY = baseY + line * lineHeight;
}

void KeyBack(TCHAR str[][maxLength], int& line, int& length, int& posX, int& posY) {

}

void KeyEscape(TCHAR str[][maxLength], int& line, int& length,
	int& posX, int& posY) {
	for (int i = 0; i < maxLine; ++i) {
		for (int k = 0; k < maxLength; ++k) {
			str[i][k] = '\0';
		}
	}
	posX = baseX;
	posY = baseY;
}



LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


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
		100, 100, 1280, 720,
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
	NotePad note;
	CaretPos caret;


	switch (msg) {
	case WM_CREATE: {

		CreateCaret(hWnd, NULL, 2, 15);
		SetCaretPos(baseX, baseY);
		ShowCaret(hWnd);
		break;
	}
	case WM_CHAR: {
		if (wParam >= 32) {

			break;
		}
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			
		}
		if (wParam == VK_LEFT) {
		
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_RIGHT) {
		
			
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_BACK) {

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_ESCAPE) {
		
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
	}
	case WM_DESTROY: {
		HideCaret(hWnd);
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}