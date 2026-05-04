#include <windows.h>
#include <random>
#include "resource1.h"

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 4-4";
using namespace std;

const int bSize = 10;

random_device rd;
mt19937 gen(rd());
uniform_int_distribution uip(0, bSize - 1);
uniform_int_distribution uir(0, 2);	// cell 랜덤으로 뽑기
uniform_int_distribution uic(0, 255);

COLORREF MakeRandomColor() {
	return RGB(uic(gen), uic(gen), uic(gen));
}

enum Cell {
	Bomb,
	PIE,
	Item,
	Empty
};
enum PieDir
{
	PIE_LEFT_TOP,
	PIE_RIGHT_TOP,
	PIE_LEFT_BOTTOM,
	PIE_RIGHT_BOTTOM,
	PIE_NONE
};

struct PieInfo
{
	bool active = false;
	PieDir dir = PIE_NONE;
	int setId = -1;
	COLORREF color = RGB(255, 255, 255);
};

struct Board {
	Cell cell[bSize][bSize];
	COLORREF color[bSize][bSize];
	PieInfo pies[bSize][bSize];
};

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static Board board{};
	static int cellSize;
	static int bombCnt{};
	static int pieCnt{};
	static int itemCnt{};
	static int pieNum{};
	static int scoreCnt{};
	static bool visible[bSize][bSize];
	static bool hintVisible = false;
	static bool textDraw = false;
	static bool mouseDrag = false;
	static bool flagWin = false;
	switch (msg)
	{
	case WM_CREATE:
	{
		RECT rt;
		GetClientRect(hWnd, &rt);

		for (int y = 0; y < bSize; ++y)
		{
			for (int x = 0; x < bSize; ++x)
			{
				board.cell[y][x] = Empty;
				board.color[y][x] = RGB(255, 255, 255);

				board.pies[y][x].active = false;
				board.pies[y][x].dir = PIE_NONE;
				board.pies[y][x].setId = -1;
				board.pies[y][x].color = RGB(255, 255, 255);
				visible[y][x] = false;
			}
		}

		int width = rt.right - rt.left;
		int height = rt.bottom - rt.top;
		cellSize = (width < height ? width : height) / bSize;

		break;
	}
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case ID_GAME_START:
		{
			// 보드 셋
			while (bombCnt < 20)
			{
				int x = uip(gen);
				int y = uip(gen);

				if (x <= 0 || x >= bSize - 1 || y <= 0 || y >= bSize - 1)
				{
					continue;
				}

				if (board.cell[y][x] != Empty)
				{
					continue;
				}

				board.cell[y][x] = Bomb;
				++bombCnt;
			}

			// PIE 20개 배치, 5세트 * 4조각
			COLORREF pieSetColor[5] =
			{
				RGB(120, 200, 80),
				RGB(255, 180, 0),
				RGB(100, 180, 255),
				RGB(220, 120, 220),
				RGB(255, 120, 120)
			};

			for (int set = 0; set < 5; ++set)
			{
				for (int part = 0; part < 4; ++part)
				{
					int x, y;

					do
					{
						x = uip(gen);
						y = uip(gen);
					} while (
						x <= 0 || x >= bSize - 1 ||
						y <= 0 || y >= bSize - 1 ||
						board.cell[y][x] != Empty
						);

					board.cell[y][x] = PIE;

					board.pies[y][x].active = true;
					board.pies[y][x].setId = set;
					board.pies[y][x].color = pieSetColor[set];
					board.pies[y][x].dir = (PieDir)part;

					++pieCnt;
				}
			}

			// Item 10개 배치
			while (itemCnt < 10)
			{
				int x = uip(gen);
				int y = uip(gen);

				if (x <= 0 || x >= bSize - 1 || y <= 0 || y >= bSize - 1)
				{
					continue;
				}

				if (board.cell[y][x] != Empty)
				{
					continue;
				}

				board.cell[y][x] = Item;
				++itemCnt;
			}

			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case ID_GAME_END:
		{
			DestroyWindow(hWnd);
			break;
		}
		case ID_HINT:
		{
			hintVisible = true;

			SetTimer(hWnd, 1, 1000, NULL);

			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case ID_SCORE:
		{
			textDraw = !textDraw;

			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		}
		break;
	}
	case WM_TIMER:
	{
		if (wParam == 1)
		{
			hintVisible = false;

			KillTimer(hWnd, 1);
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONDOWN:
	{
		int mx = LOWORD(lParam);
		int my = HIWORD(lParam);

		int b_mx = mx / cellSize;
		int b_my = my / cellSize;
		if (!flagWin) {
			if (b_mx >= 0 && b_mx < bSize && b_my >= 0 && b_my < bSize)
			{
				if (!visible[b_my][b_mx])
				{
					visible[b_my][b_mx] = true;

					if (board.cell[b_my][b_mx] == PIE)
					{
						++scoreCnt;
					}
					else if (board.cell[b_my][b_mx] == Empty)
					{
						board.color[b_my][b_mx] = RGB(255, 0, 255);
					}
					else if (board.cell[b_my][b_mx] == Bomb)
					{
						DestroyWindow(hWnd);
						break;
					}
					else if (board.cell[b_my][b_mx] == Item)
					{
						bool openSet[5]{}; // 5세트니까 0~4

						// 1. 현재 열려 있는 PIE들의 setId 저장
						for (int i = 0; i < bSize; ++i)
						{
							for (int j = 0; j < bSize; ++j)
							{
								if (visible[i][j] && board.cell[i][j] == PIE)
								{
									int id = board.pies[i][j].setId;

									if (id >= 0 && id < 5)
									{
										openSet[id] = true;
									}
								}
							}
						}

						// 2. 같은 setId를 가진 PIE 전부 열기
						for (int i = 0; i < bSize; ++i)
						{
							for (int j = 0; j < bSize; ++j)
							{
								if (board.cell[i][j] == PIE)
								{
									int id = board.pies[i][j].setId;

									if (id >= 0 && id < 5 && openSet[id])
									{
										if (!visible[i][j])
										{
											visible[i][j] = true;
											++scoreCnt;
										}
									}
								}
							}
						}
					}
				}
			}
		}
		if (scoreCnt == 20)
		{
			flagWin = true;
		}
		mouseDrag = true;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_MOUSEMOVE:
	{
		if (!flagWin) {
			if (mouseDrag)
			{
				int mx = LOWORD(lParam) / cellSize;
				int my = HIWORD(lParam) / cellSize;

				if (mx >= 0 && mx < bSize && my >= 0 && my < bSize)
				{
					if (!visible[my][mx])
					{
						visible[my][mx] = true;

						if (board.cell[my][mx] == PIE)
						{
							++scoreCnt;
						}
						else if (board.cell[my][mx] == Empty)
						{
							board.color[my][mx] = RGB(255, 0, 255);
						}
						else if (board.cell[my][mx] == Bomb)
						{
							DestroyWindow(hWnd);
							break;
						}
						else if (board.cell[my][mx] == Item)
						{
							bool openSet[5]{}; // 5세트니까 0~4

							// 1. 현재 열려 있는 PIE들의 setId 저장
							for (int i = 0; i < bSize; ++i)
							{
								for (int j = 0; j < bSize; ++j)
								{
									if (visible[i][j] && board.cell[i][j] == PIE)
									{
										int id = board.pies[i][j].setId;

										if (id >= 0 && id < 5)
										{
											openSet[id] = true;
										}
									}
								}
							}

							// 2. 같은 setId를 가진 PIE 전부 열기
							for (int i = 0; i < bSize; ++i)
							{
								for (int j = 0; j < bSize; ++j)
								{
									if (board.cell[i][j] == PIE)
									{
										int id = board.pies[i][j].setId;

										if (id >= 0 && id < 5 && openSet[id])
										{
											if (!visible[i][j])
											{
												visible[i][j] = true;
												++scoreCnt;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
		if (scoreCnt == 20)
		{
			flagWin = true;
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONUP:
	{
		mouseDrag = false;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);



		// 더블버퍼링
		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(
			hDC,
			rt.right - rt.left,
			rt.bottom - rt.top
		);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		// 배경 흰색으로 채우기
		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		// 보드 크기 계산
		int width = rt.right - rt.left;
		int height = rt.bottom - rt.top;
		int cellSize = (width < height ? width : height) / bSize;

		int startX = 0;
		int startY = 0;

		// 보드판 그리기
		for (int y = 0; y < bSize; ++y)
		{
			int top = startY + y * cellSize;
			int bottom = top + cellSize;

			for (int x = 0; x < bSize; ++x)
			{
				int left = startX + x * cellSize;
				int right = left + cellSize;
				Rectangle(memDC, left, top, right, bottom);
			}
		}
		for (int y = 0; y < bSize; ++y)
		{
			int top = startY + y * cellSize;
			int bottom = top + cellSize;

			for (int x = 0; x < bSize; ++x)
			{
				if (visible[y][x]) {
					int left = startX + x * cellSize;
					int right = left + cellSize;
					if (board.cell[y][x] == Item)
					{
						HBRUSH ItemBrush, oldIBrush;
						ItemBrush = CreateSolidBrush(RGB(255, 255, 0));
						oldIBrush = (HBRUSH)SelectObject(memDC, (HBRUSH)ItemBrush);
						POINT pt[4];
						pt[0] = { (right + left) / 2, top };
						pt[1] = { left, (bottom + top) / 2 };
						pt[2] = { (right + left) / 2, bottom };
						pt[3] = { right, (bottom + top) / 2 };
						Polygon(memDC, pt, 4);
						SelectObject(memDC, oldIBrush);
						DeleteObject(ItemBrush);
					}
					else if (board.cell[y][x] == Bomb)
					{
						SetTextColor(memDC, RGB(255, 0, 0));
						SetBkMode(memDC, TRANSPARENT);
						int left = startX + x * cellSize;
						int right = left + cellSize;
						RECT textRt(left, top, right, bottom);
						DrawText(
							memDC,
							L"B",
							-1,
							&textRt,
							DT_CENTER | DT_VCENTER | DT_SINGLELINE
						);
					}
					else if (board.cell[y][x] == Empty)
					{
						HBRUSH emptyBrush, oldEBrush;
						emptyBrush = CreateSolidBrush(board.color[y][x]);
						oldEBrush = (HBRUSH)SelectObject(memDC, (HBRUSH)emptyBrush);
						Rectangle(memDC, left, top, right, bottom);
						SelectObject(memDC, oldEBrush);
						DeleteObject(emptyBrush);
					}
					else if (board.cell[y][x] == PIE)
					{
						HPEN piePen = CreatePen(PS_SOLID, 2, RGB(0, 80, 200));
						HBRUSH pieBrush = CreateSolidBrush(board.pies[y][x].color);

						HPEN oldPen = (HPEN)SelectObject(memDC, piePen);
						HBRUSH oldPieBrush = (HBRUSH)SelectObject(memDC, pieBrush);

						int margin = 4;
						int l = left + margin;
						int t = top + margin;
						int r = right - margin;
						int b = bottom - margin;

						int cx = (l + r) / 2;
						int cy = (t + b) / 2;

						switch (board.pies[y][x].dir)
						{
						case PIE_LEFT_TOP:
							// 왼쪽 위 1/4
							Pie(memDC, l, t, r, b, cx, t, l, cy);
							break;

						case PIE_RIGHT_TOP:
							// 오른쪽 위 1/4
							Pie(memDC, l, t, r, b, r, cy, cx, t);
							break;

						case PIE_LEFT_BOTTOM:
							// 왼쪽 아래 1/4
							Pie(memDC, l, t, r, b, l, cy, cx, b);
							break;

						case PIE_RIGHT_BOTTOM:
							// 오른쪽 아래 1/4
							Pie(memDC, l, t, r, b, cx, b, r, cy);
							break;
						}
						SelectObject(memDC, oldPen);
						SelectObject(memDC, oldPieBrush);
						DeleteObject(piePen);
						DeleteObject(pieBrush);
					}
				}
				else if (!visible[y][x] && hintVisible)
				{
					int left = startX + x * cellSize;
					int right = left + cellSize;
					if (board.cell[y][x] == Item)
					{
						HBRUSH ItemBrush, oldIBrush;
						ItemBrush = CreateSolidBrush(RGB(255, 255, 0));
						oldIBrush = (HBRUSH)SelectObject(memDC, (HBRUSH)ItemBrush);
						POINT pt[4];
						pt[0] = { (right + left) / 2, top };
						pt[1] = { left, (bottom + top) / 2 };
						pt[2] = { (right + left) / 2, bottom };
						pt[3] = { right, (bottom + top) / 2 };
						Polygon(memDC, pt, 4);
						SelectObject(memDC, oldIBrush);
						DeleteObject(ItemBrush);
					}
					else if (board.cell[y][x] == Bomb)
					{
						SetTextColor(memDC, RGB(255, 0, 0));
						SetBkMode(memDC, TRANSPARENT);
						int left = startX + x * cellSize;
						int right = left + cellSize;
						RECT textRt(left, top, right, bottom);
						DrawText(
							memDC,
							L"B",
							-1,
							&textRt,
							DT_CENTER | DT_VCENTER | DT_SINGLELINE
						);
					}
					else if (board.cell[y][x] == PIE)
					{
						HPEN piePen = CreatePen(PS_SOLID, 2, RGB(0, 80, 200));
						HBRUSH pieBrush = CreateSolidBrush(board.pies[y][x].color);

						HPEN oldPen = (HPEN)SelectObject(memDC, piePen);
						HBRUSH oldPieBrush = (HBRUSH)SelectObject(memDC, pieBrush);

						int margin = 4;
						int l = left + margin;
						int t = top + margin;
						int r = right - margin;
						int b = bottom - margin;

						int cx = (l + r) / 2;
						int cy = (t + b) / 2;

						switch (board.pies[y][x].dir)
						{
						case PIE_LEFT_TOP:
							// 왼쪽 위 1/4
							Pie(memDC, l, t, r, b, cx, t, l, cy);
							break;

						case PIE_RIGHT_TOP:
							// 오른쪽 위 1/4
							Pie(memDC, l, t, r, b, r, cy, cx, t);
							break;

						case PIE_LEFT_BOTTOM:
							// 왼쪽 아래 1/4
							Pie(memDC, l, t, r, b, l, cy, cx, b);
							break;

						case PIE_RIGHT_BOTTOM:
							// 오른쪽 아래 1/4
							Pie(memDC, l, t, r, b, cx, b, r, cy);
							break;
						}
						SelectObject(memDC, oldPen);
						SelectObject(memDC, oldPieBrush);
						DeleteObject(piePen);
						DeleteObject(pieBrush);
					}
				}
			}
		}

		if (textDraw)
		{
			TCHAR str[100]{};
			wsprintf(str, TEXT("Score: %d"), scoreCnt);
			TextOut(memDC, (rt.right + rt.left) / 2, (rt.bottom + rt.top) / 2, str, lstrlen(str));
		}
		if (flagWin)
		{
			TCHAR str[100]{};
			wsprintf(str, TEXT("WIN!!!"));
			TextOut(memDC, (rt.right + rt.left) / 2,  rt.top, str, lstrlen(str));
		}

		// 메모리 DC 내용을 실제 화면에 복사
		BitBlt(
			hDC,
			0, 0,
			rt.right - rt.left,
			rt.bottom - rt.top,
			memDC,
			0, 0,
			SRCCOPY
		);

		SelectObject(memDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		PostQuitMessage(0);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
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
	WndClass.lpszMenuName = MAKEINTRESOURCE(IDR_MENU1);
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

	RegisterClassEx(&WndClass);

	hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		100, 100, 800, 800,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}