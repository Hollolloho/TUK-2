#include <windows.h>
#include <random>

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> uidX(100, 400);	// X 위치
std::uniform_int_distribution<int> uidY(100, 300);	// Y 위치
std::uniform_int_distribution<int> uidSc(65, 90);	// 랜덤문자
std::uniform_int_distribution<int> ucd(0, 255);		// 색깔

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";
int rectX[2]{};
int rectY[2]{};
int length{};
int height{};
COLORREF danColor[17];   // 2~16단 색 저장

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

COLORREF makeRandomColor() {	// 랜덤 색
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

	switch (msg) {
	case WM_CREATE: {

		return 0;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
		RECT rect{};
		SIZE size{};
		GetClientRect(hWnd, &rect);
		int clientW = rect.right - rect.left;
		int clientH = rect.bottom - rect.top;

		int maxLength = clientW / 2 - 1;
		int maxHeight = clientH / 2 - 1;
		int maxStartX = clientW / 2 - 1;
		int maxStartY = clientH / 2 - 1;

		if (maxLength < 101) maxLength = 101;
		if (maxHeight < 101) maxHeight = 101;
		if (maxStartX < 1) maxStartX = 1;
		if (maxStartY < 1) maxStartY = 1;

		std::uniform_int_distribution<int> uidLen(101, maxLength);
		std::uniform_int_distribution<int> uidHei(101, maxHeight);
		std::uniform_int_distribution<int> uidStartX(1, maxStartX);
		std::uniform_int_distribution<int> uidStartY(1, maxStartY);

		length = uidLen(gen);
		height = uidHei(gen);

		rectX[0] = uidStartX(gen);
		rectY[0] = uidStartY(gen);

		rectX[1] = rectX[0] + length;
		rectY[1] = rectY[0] + height;

		TEXTMETRIC tm{};

		GetTextMetrics(hDC, &tm);
		SetBkMode(hDC, TRANSPARENT);

		int charW = tm.tmAveCharWidth;
		int charH = tm.tmHeight + tm.tmExternalLeading;

		int left = rectX[0];
		int top = rectY[0];

		if (left < 1) left = 1;
		if (top < 1) top = 1;
		
		int cols = length / charW;
		int rows = height / charH;

		if (cols < 2) cols = 2;
		if (rows < 2) rows = 2;
		if (cols > 99) cols = 99;

		int maxCols = (rect.right - left) / charW;
		int maxRows = (rect.bottom - top) / charH;

		if (cols > maxCols) cols = maxCols;
		if (rows > maxRows) rows = maxRows;

		if (cols < 2) cols = 2;
		if (rows < 2) rows = 2;
		if (cols > 99) cols = 99;

		int bottom = top + (rows - 1) * charH;

		TCHAR topStr[100]{};
		TCHAR bottomStr[100]{};
		TCHAR leftCh[2]{};
		TCHAR rightCh[2]{};

		for (int i = 0; i < cols; ++i) {
			topStr[i] = (wchar_t)uidSc(gen);
			bottomStr[i] = (wchar_t)uidSc(gen);
		}

		topStr[cols] = L'\0';
		bottomStr[cols] = L'\0';

		COLORREF topColor = makeRandomColor();
		COLORREF bottomColor = makeRandomColor();
		COLORREF leftColor = makeRandomColor();
		COLORREF rightColor = makeRandomColor();

		GetTextExtentPoint32(hDC, topStr, lstrlen(topStr), &size);

		colorChange(hDC, topColor);
		TextOut(hDC, left, top, topStr, cols);

		colorChange(hDC, bottomColor);
		TextOut(hDC, left, bottom, bottomStr, cols);

		for (int i = 1; i < rows - 1; ++i) {
			leftCh[0] = uidSc(gen);
			leftCh[1] = L'\0';

			rightCh[0] = uidSc(gen);
			rightCh[1] = L'\0';

			colorChange(hDC, leftColor);
			TextOut(hDC, left, top + i * charH, leftCh, 1);

			colorChange(hDC, rightColor);
			TextOut(hDC, left + size.cx, top + i * charH, rightCh, 1);
		}

		EndPaint(hWnd, &ps);
		return 0;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		return 0;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}