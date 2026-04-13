#include <windows.h>
#include <random>

using namespace std;

std::random_device rd;
std::mt19937 gen(rd());

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Practice 2-13	";

const int maxSize = 40;
const int max_num = 10;
const int startX = 0;
const int startY = 0;

struct Diagram {
	int x{};
	int y{};
	int centerX{};
	int centerY{};
	double size{};
	int shape{};
	bool numCheck = false;
	COLORREF color{};
};


COLORREF makeRandomColor() {
	std::uniform_int_distribution uic(0, 255);
	return RGB(uic(gen), uic(gen), uic(gen));
}

int makeRandomPos() {	// 랜덤 좌표 설정
	std::uniform_int_distribution uir(0, 38);
	return uir(gen);
}

int makeRandomSize() {
	std::uniform_int_distribution uid(1, 3);
	return uid(gen);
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
		0, 0, 800, 800,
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
	HBRUSH hBrush, oldBrush;
	HPEN hPen, oldPen;
	RECT bigRect;
	RECT rect;
	static Diagram diagram[10];
	static Diagram saveDiagram[max_num];

	static int cellSize{};
	static int clientW{};
	static int clientH{};
	static int num{};
	static bool checkC = false;
	static bool checkNum[max_num]{ false };

	switch (msg) {
	case WM_CREATE:
	{
		hDC = GetDC(hWnd);
		GetClientRect(hWnd, &bigRect);
		clientW = bigRect.right - bigRect.left;
		clientH = bigRect.bottom - bigRect.top;
		cellSize = min(clientW / 40, clientH / 40);
		break;

	}
	case WM_CHAR:
	{
		switch (wParam) {
		case 'e':
		{
			if (num < 10) {
				diagram[num].x = startX + makeRandomPos();
				diagram[num].y = startY + makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].shape = 1;
				diagram[num].size = cellSize;
				diagram[num].color = makeRandomColor();
				++num;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else {
				for (int i = 0; i < max_num - 1; ++i) {
					diagram[i] = diagram[i + 1];
				}
				num = max_num - 1;
				diagram[num].x = makeRandomPos();
				diagram[num].y = makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].size = cellSize;
				diagram[num].color = makeRandomColor();
				diagram[num].numCheck = false;
				diagram[num].shape = 1;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}

			break;
		}
		case 't':
		{
			if (num < 10) {
				diagram[num].x = makeRandomPos();
				diagram[num].y = makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].size = cellSize;
				diagram[num].shape = 2;
				diagram[num].color = makeRandomColor();
				++num;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else {
				for (int i = 0; i < max_num - 1; ++i) {
					diagram[i] = diagram[i + 1];
				}
				num = max_num - 1;
				diagram[num].x = makeRandomPos();
				diagram[num].y = makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].size = cellSize;
				diagram[num].color = makeRandomColor();
				diagram[num].numCheck = false;
				diagram[num].shape = 2;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			break;

		}
		case 'r':
		{
			if (num < 10) {
				diagram[num].x = makeRandomPos();
				diagram[num].y = makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].size = cellSize;
				diagram[num].color = makeRandomColor();
				diagram[num].shape = 3;
				++num;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else {
				for (int i = 0; i < max_num - 1; ++i) {
					diagram[i] = diagram[i + 1];
				}
				num = max_num - 1;
				diagram[num].x = makeRandomPos();
				diagram[num].y = makeRandomPos();
				diagram[num].centerX = startX + diagram[num].x * cellSize + (cellSize / 2);
				diagram[num].centerY = startY + diagram[num].y * cellSize + (cellSize / 2);
				diagram[num].size = cellSize;
				diagram[num].color = makeRandomColor();
				diagram[num].numCheck = false;
				diagram[num].shape = 3;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			break;
		}
		case 'c':
		{
			if (!checkC) {
				for (int i = 0; i < num; ++i) {
					if (diagram[i].numCheck) {
						int baseShape = diagram[i].shape;
						for (int k = i; k < num; ++k) {
							if (baseShape == diagram[k].shape) {
								saveDiagram[k] = diagram[k];
								checkNum[k] = true;
								while (diagram[k].shape == baseShape) {
									diagram[k].shape = makeRandomSize();
								}
							}
						}
					}
				}
				checkC = true;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			else if (checkC) {
				for (int i = 0; i < max_num; ++i) {
					if (checkNum[i]) {
						diagram[i].shape = saveDiagram[i].shape;
					}
				}
				checkC = false;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			break;
		}
		case 'd':
		{
			for (int i = num - 1; i >= 0; --i) {
				if (diagram[i].numCheck) {
					for (int k = i; k < num; ++k) {
						diagram[k] = diagram[k + 1];
					}
					diagram[num] = Diagram{};
					--num;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case'p':
		{
			memset(diagram, NULL, sizeof(diagram));
			num = 0;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case'q':
		{
			PostQuitMessage(0);
			break;
		}
		case '1':
		{
			diagram[0].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '2':
		{
			diagram[1].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '3':
		{
			diagram[2].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '4':
		{
			diagram[3].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '5':
		{
			diagram[4].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '6':
		{
			diagram[5].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '7':
		{
			diagram[6].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '8':
		{
			diagram[7].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '9':
		{
			diagram[8].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case '10':
		{
			diagram[9].numCheck = true;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		}
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_OEM_PLUS:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck) {
					diagram[i].size += cellSize;
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case VK_OEM_MINUS:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck) {
					diagram[i].size = diagram[i].size * 0.5;

				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case VK_UP:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck && diagram[i].y > 0) {
					--diagram[i].y;
					diagram[i].centerY = startY + diagram[i].y * cellSize + (cellSize / 2);
				}
				else if (diagram[i].numCheck) {
					diagram[i].y = maxSize - 2;
					diagram[i].centerY = startY + diagram[i].y * cellSize + (cellSize / 2);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case VK_LEFT:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck && diagram[i].x > 0) {
					--diagram[i].x;
					diagram[i].centerX = startX + diagram[i].x * cellSize + (cellSize / 2);
				}
				else if (diagram[i].numCheck) {
					diagram[i].x = maxSize - 2;
					diagram[i].centerX = startX + diagram[i].x * cellSize + (cellSize / 2);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		case VK_DOWN:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck && diagram[i].y < maxSize - 2) {
					++diagram[i].y;
					diagram[i].centerY = startY + diagram[i].y * cellSize + (cellSize / 2);
				}
				else if (diagram[i].numCheck) {
					diagram[i].y = 0;
					diagram[i].centerY = startY + diagram[i].y * cellSize + (cellSize / 2);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		case VK_RIGHT:
		{
			for (int i = 0; i < num; ++i) {
				if (diagram[i].numCheck && diagram[i].x < maxSize - 2) {
					++diagram[i].x;
					diagram[i].centerX = startX + diagram[i].x * cellSize + (cellSize / 2);
				}
				else if (diagram[i].numCheck) {
					diagram[i].x = 0;
					diagram[i].centerX = startX + diagram[i].x * cellSize + (cellSize / 2);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		}
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);
		TCHAR lpOut[100];
		// 보드판 그리기
		rect.left = startX;
		rect.top = startY;
		rect.right = startX + cellSize;
		rect.bottom = startY + cellSize;

		for (int i = 0; i < 39; ++i) {
			for (int k = 0; k < 39; ++k) {
				Rectangle(hDC, rect.left + k * cellSize, rect.top + i * cellSize,
					rect.right + k * cellSize, rect.bottom + i * cellSize);
			}
		}


		// 선택된 도형 그리기
		for (int i = 0; i < num; ++i) {

			int half = diagram[i].size / 2;

			int left = diagram[i].centerX - half;
			int right = diagram[i].centerX + half;
			int top = diagram[i].centerY - half;
			int bottom = diagram[i].centerY + half;

			if (diagram[i].numCheck) {
				hPen = CreatePen(PS_SOLID, 5, RGB(0, 0, 255));
				oldPen = (HPEN)SelectObject(hDC, hPen);

				hBrush = CreateSolidBrush(diagram[i].color);
				oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int left2 = diagram[i].centerX - half;
				int right2 = diagram[i].centerX + half;
				int top2 = diagram[i].centerY - half;
				int bottom2 = diagram[i].centerY + half;

				if (diagram[i].shape == 1) {
					Ellipse(hDC, left2, top2, right2, bottom2);
				}
				else if (diagram[i].shape == 2) {
					POINT point[3] = {
						{ left2 + (cellSize / 2), top2 },
						{ left2, bottom2 },
						{ right2, bottom2 }
					};
					Polygon(hDC, point, 3);
				}
				else if (diagram[i].shape == 3) {
					Rectangle(hDC, left2, top2, right2, bottom2);
				}

				SelectObject(hDC, oldBrush);
				SelectObject(hDC, oldPen);
				DeleteObject(hBrush);
				DeleteObject(hPen);
			}
			hBrush = CreateSolidBrush(diagram[i].color);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);
			if (!diagram[i].numCheck) {
				if (diagram[i].shape == 1) {
					Ellipse(hDC, left, top, right, bottom);
				}
				else if (diagram[i].shape == 2) {
					POINT point[3] = {
						{ left + (diagram[i].size / 2), top },
						{ left, bottom },
						{ right, bottom }
					};
					Polygon(hDC, point, 3);
				}
				else if (diagram[i].shape == 3) {
					Rectangle(hDC, left, top, right, bottom);
				}
			}

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY:
	{
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}
