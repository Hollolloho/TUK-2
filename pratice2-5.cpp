#include <windows.h>
#include <random>


std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution uidX(100, 500);
std::uniform_int_distribution uidY(100, 400);
std::uniform_int_distribution ucd(0, 255);

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";

const int maxLine = 5;
const int maxLength = 20;
const int lineHeight = 15;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);



// 색상 랜덤 지정
COLORREF rndColor() {
	return RGB(ucd(gen), ucd(gen), ucd(gen));
}

COLORREF changeColor(HDC hDC, COLORREF color) {
	return SetTextColor(hDC, color);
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


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;

	static COLORREF textColor;
	static TCHAR str[maxLine][maxLength];

	static int baseX;
	static int baseY;
	static int lineCnt;
	static int lengthCnt;
	static int currentLine;

	switch (msg) {
	case WM_CREATE: {
		CreateCaret(hWnd, NULL, 5, 15);
		ShowCaret(hWnd);
		baseX = uidX(gen);
		baseY = uidY(gen);

		textColor = rndColor();

		lineCnt = 0;
		lengthCnt = 0;

		for (int i = 0; i < maxLine; ++i) {
			for (int j = 0; j < maxLength; ++j) {
				str[i][j] = '\0';
			}
		}
		break;
	}
	case WM_CHAR: {
		if ('A' <= wParam && wParam <= 'Z' ||
			'a' <= wParam && wParam <= 'z')
		{
			if (lengthCnt < maxLength - 1) {
				str[lineCnt][lengthCnt] = wParam;
				++lengthCnt;
				str[lineCnt][lengthCnt] = '\0';
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else {
				if (lineCnt < maxLine - 1) {
					++lineCnt;
					lengthCnt = 0;
					str[lineCnt][lengthCnt] = wParam;
					++lengthCnt;
					str[lineCnt][lengthCnt] = '\0';
					InvalidateRect(hWnd, NULL, TRUE);
					break;
				}
			}
		}
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			int nextLen = lstrlen(str[lineCnt]);
			if (lineCnt < maxLine - 1) {
				++lineCnt;
				lstrcpy(str[lineCnt], str[lineCnt - 1]);
				lengthCnt = nextLen;
				memset(str[lineCnt - 1], 0, sizeof(str[lineCnt - 1]));
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
		}
		else if (wParam == VK_BACK) {
			int len = lstrlen(str[lineCnt]);
			if (len > 0) {
				str[lineCnt][lengthCnt-1] = '\0';
				--lengthCnt;
			}
			if (lengthCnt < 0) {
				lengthCnt = 0;
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		else if (wParam == VK_ESCAPE) {
			DestroyWindow(hWnd);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
		changeColor(hDC, textColor);
		SIZE size;

		GetTextExtentPoint32(hDC, str[lineCnt], lstrlen(str[lineCnt]), &size);

		SetCaretPos(baseX + size.cx, baseY + lineCnt * lineHeight);
		// 캐럿의 Y좌표 위치는 줄수에다가 Y축의 폭 즉 size.cy를 곱해줘야
		// 다음 번째로 캐럿이 넘어감.
		for (int i = 0; i <= lineCnt; ++i) {
			TextOut(hDC, baseX, baseY + i * 15, str[i], lstrlen(str[i]));
		}
		
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		HideCaret(hWnd);
		PostQuitMessage(0);
		return 0;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}