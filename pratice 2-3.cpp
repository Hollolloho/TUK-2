#include <windows.h>
#include <random>

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution uid(2, 16);
std::uniform_int_distribution ucd(0, 255);

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";
int rndNum = 0;
COLORREF danColor[17];   // 2~16단 색 저장

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

COLORREF makeRandomColor() {
	return RGB(ucd(gen), ucd(gen), ucd(gen));
}

void colorChange(HDC hDc, COLORREF color) {
	SetTextColor(hDc, color);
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

	return 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	TCHAR lpOut[100];

	switch (msg) {
	case WM_CREATE: {
		

		// 짝수일 때 사용할 단별 색 미리 저장
		for (int i = 2; i <= 16; ++i) {
			danColor[i] = makeRandomColor();
		}
		break;
	}

	case WM_PAINT: {
		rndNum = uid(gen);
		hDC = BeginPaint(hWnd, &ps);
		int highX = 20;
		int lowX = 20;

		wsprintf(lpOut, L"몇 등분: %d (최대 16단)", rndNum);
		TextOut(hDC, 10, 0, lpOut, lstrlen(lpOut));

		if (rndNum % 2 == 0) {
			// 짝수: 같은 단은 같은 색
			for (int dan = 2; dan < rndNum + 1; ++dan) {
				int y = 20;
				colorChange(hDC, danColor[dan]);
				for (int i = 1; i < 10; ++i) {
					wsprintf(lpOut, L"%d x %d = %d", dan, i, dan * i);
					TextOut(hDC, highX, y, lpOut, lstrlen(lpOut));
					y += 20;
				}
				highX += 1280 / rndNum;
			}

			for (int dan = rndNum; dan > 1; --dan) {
				int y = 320;
				colorChange(hDC, danColor[dan]);
				for (int i = 1; i < 10; ++i) {
					wsprintf(lpOut, L"%d x %d = %d", dan, i, dan * i);
					TextOut(hDC, lowX, y, lpOut, lstrlen(lpOut));
					y += 20;
				}
				lowX += 1280 / rndNum;
			}
		}
		else {
			// 홀수: 각 줄마다 색 변경
			for (int dan = 2; dan < rndNum + 1; ++dan) {
				int y = 20;
				for (int i = 1; i < 10; ++i) {
					colorChange(hDC, makeRandomColor());
					wsprintf(lpOut, L"%d x %d = %d", dan, i, dan * i);
					TextOut(hDC, highX, y, lpOut, lstrlen(lpOut));
					y += 20;
				}
				highX += 1280 / rndNum;
			}

			for (int dan = rndNum; dan > 1; --dan) {
				int y = 320;
				for (int i = 1; i < 10; ++i) {
					colorChange(hDC, makeRandomColor());
					wsprintf(lpOut, L"%d x %d = %d", dan, i, dan * i);
					TextOut(hDC, lowX, y, lpOut, lstrlen(lpOut));
					y += 20;
				}
				lowX += 1280 / rndNum;
			}
		}

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}