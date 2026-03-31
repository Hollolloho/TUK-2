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
	TCHAR pad[maxLine][maxLength]{};
	int line{};
	int length{};
};
struct CaretPos {
	int X = baseX;
	int Y = baseY;
};

void EnterWParam(TCHAR str[][maxLength], WPARAM wParam, int& line, int& length, 
	int& posX, int& posY) {
	if (wParam < 32) return;
	int len = lstrlen(str[line]);
	if (length < maxLength - 1) {
		str[line][length] = wParam;
		++length;
		++posX;
		if (len < length) {
			str[line][length] = '\0';
		}
	}
	else {
		if (line < maxLine - 1) {
			++line;
			length = 0;
			posX = 0;
			posY = baseY + line * lineHeight;
		}
		else {
			line = 0;
			length = 0;
			posX = baseX;
			posY = baseY + line * lineHeight;
		}
	}
}

void KeyEnter(int& line, int& length, int& posX, int& posY) {
	if (line < maxLine - 1) {
		++line;
		length = 0;
		posX = length;
		posY = baseY + line * lineHeight;
	}
}

void KeyBack(TCHAR str[][maxLength], int& line, int& length, int& posX, int& posY) {
	if (line > 0 && line < maxLine - 1) {
		int prevStr = lstrlen(str[line - 1]); // 이전줄 길이
		int curStr = lstrlen(str[line]);	// 현재 줄 길이
		int nextStr = lstrlen(str[line + 1]);	// 다음 줄 길이

		if (curStr == maxLength) {	// 최대 길이일때
			str[line][length] = str[line + 1][baseX];
			for (int i = 0; i < nextStr - 1; ++i) {
				str[line + 1][i] = str[line + 1][i + 1];
			}
			str[line + 1][nextStr] = '\0';
		}
		else if (prevStr + curStr <= maxLength) {	// 이전줄과 현재줄을 더해도 
			for (int i = 0; i < curStr - 1; ++i) {		// 최대길이 이하일때
				str[line][prevStr + i] = str[line + 1][i];
			}
			str[line + 1][curStr] = '\0';
		}
		else {
			for (int i = length; i < curStr - 1; ++i) {
				str[line][i] = str[line][i + 1];
			}
		}
	}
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
	return (int)Message.wParam;
}



LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	HDC hDC;
	PAINTSTRUCT ps;
	static NotePad note;
	static CaretPos caret;
	static int len = 0;


	switch (msg) {
	case WM_CREATE: {
		CreateCaret(hWnd, NULL, 2, 15);
		SetCaretPos(baseX, baseY);
		ShowCaret(hWnd);
		break;
	}
	case WM_CHAR: {
		if (wParam >= 32) {
			EnterWParam(note.pad, wParam, note.line, note.length, caret.X, caret.Y);
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			KeyEnter(note.line, note.length, caret.X, caret.Y);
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
			KeyBack(note.pad, note.line, note.length,
				caret.X, caret.Y);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_ESCAPE) {
			KeyEscape(note.pad, note.line, note.length,
				caret.X, caret.Y);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		SIZE size{};

		for (int i = 0; i < maxLine; ++i) {
			TextOut(hDC, baseX, baseY + i * 15, note.pad[i], lstrlen(note.pad[i]));
		}
		if (caret.X > 0) {
			GetTextExtentPoint32W(hDC, note.pad[note.line], caret.X, &size);
		}
		SetCaretPos(size.cx, caret.Y);

		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		HideCaret(hWnd);
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}
