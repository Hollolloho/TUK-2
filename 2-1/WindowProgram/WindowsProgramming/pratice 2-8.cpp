#include <windows.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

const int maxLine = 5;
const int maxLength = 10;
const int baseX = 0;
const int baseY = 0;


void backSpace(TCHAR str[][maxLength], int& line, int& length, int& posX, int& posY) {
	if (line >= 0 && line < maxLine) {
		if (length > 0 && length <= maxLength - 1) {
			int strLen = lstrlen(str[line]);
			str[line][length] = '\0';
			for (int i = posX - 1; i < strLen; ++i) {
				str[line][i] = str[line][i + 1];
			}
			str[line][strLen - 1] = '\0';
			--length;
			--posX;
		}
		if (posX == 0 && length == 0) {
			--line;
			length = lstrlen(str[line]);
			posX = lstrlen(str[line]);
			posY = baseY + line * 15;
			
		}
	}
}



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

	static TCHAR input[maxLine][maxLength]{};
	static int currentLength;
	static int currentLine;
	static int currentX;
	static int currentY;
	static int len;

	switch (msg) {
	case WM_CREATE: {
		currentLength = 0;
		currentLine = 0;
		len = 0;

		currentX = baseX;
		currentY = baseY;

		CreateCaret(hWnd, NULL, 2, 15);
		SetCaretPos(baseX, baseY);
		ShowCaret(hWnd);
		break;
	}
	case WM_CHAR: {
		if (wParam >= 32) {
			if (currentX < maxLength - 1) {
				input[currentLine][currentX] = (TCHAR)wParam;

				if (currentX == currentLength) {
					++currentLength;
				}
				if (currentLength > maxLength - 1) {
					input[currentLine][currentLength] = '\0';
				}
				++currentX;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else if (currentLine < maxLine - 1) {
				++currentLine;
				currentLength = 0;
				currentX = 0;
				currentY = baseY + currentLine * 15;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else if (currentLine >= maxLine - 1) {
				currentLine = 0;
				currentLength = 0;
				currentY = 0;
				currentX = 0;

				SetCaretPos(baseX, baseY);
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
		}
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			if (currentLine < maxLine - 1) {
				++currentLine;
				currentLength = 0;
				currentX = 0;
				currentY = baseY + currentLine * 15;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
		}
		if (wParam == VK_LEFT) {
			if (currentX > 0) {
				--currentX;
			}
			if (currentX == 0) {
				if (currentLine > 0) {
					--currentLine;
					currentX = lstrlen(input[currentLine]);
					currentY = baseY + currentLine * 15;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_RIGHT) {
			if (currentX < maxLength) {
				if (input[currentLine][currentX] >= 32 && currentX < maxLength ) {
					++currentX;
				}
			}
			if (currentX == maxLength) {
				if (currentLine < maxLine - 1) {
					++currentLine;
					currentX = baseX;
					currentY = baseY + currentLine * 15;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_BACK) {
			backSpace(input, currentLine, currentLength, currentX, currentY);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_ESCAPE) {
			HideCaret(hWnd);
			PostQuitMessage(0);
			break;
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
		SIZE size{};

		for (int i = 0; i < maxLine; ++i) {
			TextOut(hDC, baseX, baseY + i * 15, input[i], lstrlen(input[i]));
		}
		if (currentX > 0) {
			GetTextExtentPoint32W(hDC, input[currentLine], currentX, &size);
		}
		SetCaretPos(size.cx, currentY);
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