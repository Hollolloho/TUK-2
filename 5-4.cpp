#include <windows.h>
#include <stdlib.h>
#include <time.h>
#include "5-4.h"

const int BOARD = 6;
const int EMPTY = 0;
const int OBSTACLE = -1;
const int CELL = 70;
const int START_X = 80;
const int START_Y = 80;
const int TILE_BITMAP_COUNT = 6;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-4";

struct TileBitmap
{
	int value;
	int resourceId;
	HBITMAP bitmap;
};

TileBitmap g_tileBitmap[TILE_BITMAP_COUNT] =
{
	{ 2, IDB_TILE_2, NULL },
	{ 4, IDB_TILE_4, NULL },
	{ 8, IDB_TILE_8, NULL },
	{ 16, IDB_TILE_16, NULL },
	{ 32, IDB_TILE_32, NULL },
	{ 64, IDB_TILE_64, NULL }
};

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

void LoadTileBitmaps()
{
	for (int i = 0; i < TILE_BITMAP_COUNT; i++)
	{
		g_tileBitmap[i].bitmap = LoadBitmap(g_hInst, MAKEINTRESOURCE(g_tileBitmap[i].resourceId));
	}
}

void DeleteTileBitmaps()
{
	for (int i = 0; i < TILE_BITMAP_COUNT; i++)
	{
		if (g_tileBitmap[i].bitmap != NULL)
		{
			DeleteObject(g_tileBitmap[i].bitmap);
			g_tileBitmap[i].bitmap = NULL;
		}
	}
}

HBITMAP FindTileBitmap(int value)
{
	for (int i = 0; i < TILE_BITMAP_COUNT; i++)
	{
		if (g_tileBitmap[i].value == value) return g_tileBitmap[i].bitmap;
	}

	return NULL;
}

// 보드 범위 검사가 여러 곳에서 필요해서 함수로 만들었다.
bool InBoard(int row, int col)
{
	return row >= 0 && row < BOARD && col >= 0 && col < BOARD;
}

// 빈 칸 중 하나를 골라 새 숫자 2를 넣는 코드가 반복되어 함수로 만들었다.
bool PutRandomBlock(int board[BOARD][BOARD])
{
	int emptyCount = 0;

	for (int i = 0; i < BOARD; i++)
	{
		for (int j = 0; j < BOARD; j++)
		{
			if (board[i][j] == EMPTY) emptyCount++;
		}
	}

	if (emptyCount == 0) return false;

	int target = rand() % emptyCount;
	int count = 0;

	for (int i = 0; i < BOARD; i++)
	{
		for (int j = 0; j < BOARD; j++)
		{
			if (board[i][j] == EMPTY)
			{
				if (count == target)
				{
					board[i][j] = 2;
					return true;
				}
				count++;
			}
		}
	}

	return false;
}

// 게임 시작이나 메뉴 설정 변경 때 보드를 새로 만들기 위해 함수로 만들었다.
void InitGame(int board[BOARD][BOARD], int obstacleCount)
{
	for (int i = 0; i < BOARD; i++)
	{
		for (int j = 0; j < BOARD; j++)
		{
			board[i][j] = EMPTY;
		}
	}

	for (int i = 0; i < obstacleCount; i++)
	{
		int row = rand() % BOARD;
		int col = rand() % BOARD;

		if (board[row][col] == EMPTY)
		{
			board[row][col] = OBSTACLE;
		}
		else
		{
			i--;
		}
	}

	PutRandomBlock(board);
	PutRandomBlock(board);
}

// 장애물로 나뉜 한 구간만 앞으로 모으고 같은 숫자는 한 번만 합친다.
bool MoveSegment(int board[BOARD][BOARD], int segmentRow[BOARD], int segmentCol[BOARD], int segmentCount)
{
	bool moved = false;
	int value[BOARD];
	int merged[BOARD] = {};
	int valueCount = 0;
	int mergeCount = 0;

	for (int i = 0; i < segmentCount; i++)
	{
		if (board[segmentRow[i]][segmentCol[i]] != EMPTY)
		{
			value[valueCount++] = board[segmentRow[i]][segmentCol[i]];
		}
	}

	for (int i = 0; i < valueCount; i++)
	{
		if (i + 1 < valueCount && value[i] == value[i + 1])
		{
			merged[mergeCount++] = value[i] * 2;
			i++;
		}
		else
		{
			merged[mergeCount++] = value[i];
		}
	}

	for (int i = 0; i < segmentCount; i++)
	{
		int next = EMPTY;
		if (i < mergeCount) next = merged[i];

		if (board[segmentRow[i]][segmentCol[i]] != next) moved = true;
		board[segmentRow[i]][segmentCol[i]] = next;
	}

	return moved;
}

// 한 줄 이동은 방향만 다르고 규칙은 같아서 함수로 만들었다.
bool MoveLine(int board[BOARD][BOARD], int sr, int sc, int dr, int dc)
{
	bool moved = false;
	int row = sr;
	int col = sc;
	int segmentRow[BOARD];
	int segmentCol[BOARD];
	int segmentCount = 0;

	while (InBoard(row, col))
	{
		if (board[row][col] == OBSTACLE)
		{
			if (MoveSegment(board, segmentRow, segmentCol, segmentCount)) moved = true;
			segmentCount = 0;
		}
		else
		{
			segmentRow[segmentCount] = row;
			segmentCol[segmentCount] = col;
			segmentCount++;
		}

		row += dr;
		col += dc;
	}

	if (MoveSegment(board, segmentRow, segmentCol, segmentCount)) moved = true;
	return moved;
}

// 마우스 드래그 방향에 따라 모든 줄을 올바른 순서로 이동시키기 위해 함수로 만들었다.
bool MoveBoard(int board[BOARD][BOARD], int direct)
{
	bool moved = false;

	if (direct == 0)
	{
		for (int i = 0; i < BOARD; i++) if (MoveLine(board, i, 0, 0, 1)) moved = true;
	}
	else if (direct == 1)
	{
		for (int i = 0; i < BOARD; i++) if (MoveLine(board, i, BOARD - 1, 0, -1)) moved = true;
	}
	else if (direct == 2)
	{
		for (int i = 0; i < BOARD; i++) if (MoveLine(board, 0, i, 1, 0)) moved = true;
	}
	else if (direct == 3)
	{
		for (int i = 0; i < BOARD; i++) if (MoveLine(board, BOARD - 1, i, -1, 0)) moved = true;
	}

	return moved;
}

// 패배 조건 확인 중 실제 보드가 바뀌면 안 되기 때문에 복사본으로 검사한다.
bool CanMove(int board[BOARD][BOARD])
{
	for (int i = 0; i < BOARD; i++)
	{
		for (int j = 0; j < BOARD; j++)
		{
			if (board[i][j] == EMPTY) return true;
		}
	}

	int temp[BOARD][BOARD];

	for (int d = 0; d < 4; d++)
	{
		for (int i = 0; i < BOARD; i++)
		{
			for (int j = 0; j < BOARD; j++) temp[i][j] = board[i][j];
		}

		if (MoveBoard(temp, d)) return true;
	}

	return false;
}

void DrawBoard(HDC hDC, int board[BOARD][BOARD], int goal, bool gameStart, bool gameWin, bool gameOver)
{
	HPEN gridPen = CreatePen(PS_SOLID, 2, RGB(45, 88, 140));
	HPEN oldPen = (HPEN)SelectObject(hDC, gridPen);
	HBRUSH emptyBrush = CreateSolidBrush(RGB(245, 245, 245));
	HBRUSH blockBrush = CreateSolidBrush(RGB(205, 205, 205));
	HBRUSH obstacleBrush = CreateHatchBrush(HS_DIAGCROSS, RGB(70, 120, 190));
	HBRUSH oldBrush;
	WCHAR str[80];

	SetBkMode(hDC, TRANSPARENT);

	for (int i = 0; i < BOARD; i++)
	{
		for (int j = 0; j < BOARD; j++)
		{
			RECT cell = { START_X + j * CELL, START_Y + i * CELL, START_X + (j + 1) * CELL, START_Y + (i + 1) * CELL };

			if (board[i][j] == OBSTACLE) oldBrush = (HBRUSH)SelectObject(hDC, obstacleBrush);
			else if (board[i][j] == EMPTY) oldBrush = (HBRUSH)SelectObject(hDC, emptyBrush);
			else oldBrush = (HBRUSH)SelectObject(hDC, blockBrush);

			Rectangle(hDC, cell.left, cell.top, cell.right, cell.bottom);
			SelectObject(hDC, oldBrush);

			if (board[i][j] == OBSTACLE)
			{
				lstrcpy(str, L"Obs");
				DrawText(hDC, str, -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			}
			else if (board[i][j] != EMPTY)
			{
				HBITMAP tileBitmap = FindTileBitmap(board[i][j]);

				if (tileBitmap != NULL)
				{
					HDC memDC = CreateCompatibleDC(hDC);
					HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, tileBitmap);
					BITMAP bitmapInfo;
					GetObject(tileBitmap, sizeof(BITMAP), &bitmapInfo);
					StretchBlt(hDC, cell.left + 2, cell.top + 2, CELL - 4, CELL - 4,
						memDC, 0, 0, bitmapInfo.bmWidth, bitmapInfo.bmHeight, SRCCOPY);
					SelectObject(memDC, oldBitmap);
					DeleteDC(memDC);
				}
				else
				{
					wsprintf(str, L"%d", board[i][j]);
					DrawText(hDC, str, -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
				}
			}
		}
	}

	wsprintf(str, L"Score : %d", goal);
	TextOut(hDC, START_X, START_Y + CELL * BOARD + 20, str, lstrlen(str));

	if (gameWin) lstrcpy(str, L"성공!");
	else if (gameOver) lstrcpy(str, L"실패!");
	else lstrcpy(str, L"");
	TextOut(hDC, START_X, 30, str, lstrlen(str));

	SelectObject(hDC, oldPen);
	DeleteObject(gridPen);
	DeleteObject(emptyBrush);
	DeleteObject(blockBrush);
	DeleteObject(obstacleBrush);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static int board[BOARD][BOARD];
	static int goal = 64;
	static int obstacleCount = 2;
	static bool gameStart = false;
	static bool gameWin = false;
	static bool gameOver = false;
	static bool mouseDrag = false;
	static int downX;
	static int downY;

	switch (msg)
	{
	case WM_CREATE:
	{
		srand((unsigned int)time(NULL));
		LoadTileBitmaps();
		InitGame(board, obstacleCount);
		break;
	}
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case IDM_START:
			gameStart = true;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		case IDM_END:
			DestroyWindow(hWnd);
			break;
		case IDM_GOAL64:
			goal = 64;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		case IDM_GOAL32:
			goal = 32;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		case IDM_OBS2:
			obstacleCount = 2;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		case IDM_OBS3:
			obstacleCount = 3;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		case IDM_OBS4:
			obstacleCount = 4;
			gameWin = false;
			gameOver = false;
			InitGame(board, obstacleCount);
			break;
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_LBUTTONDOWN:
	{
		if (gameStart && !gameWin && !gameOver)
		{
			downX = LOWORD(lParam);
			downY = HIWORD(lParam);
			mouseDrag = true;
			SetCapture(hWnd);
		}
		break;
	}
	case WM_LBUTTONUP:
	{
		if (mouseDrag)
		{
			int upX = LOWORD(lParam);
			int upY = HIWORD(lParam);
			int dx = upX - downX;
			int dy = upY - downY;
			int direct = -1;

			mouseDrag = false;
			ReleaseCapture();

			if (abs(dx) > 20 || abs(dy) > 20)
			{
				if (abs(dx) > abs(dy))
				{
					if (dx < 0) direct = 0;
					else direct = 1;
				}
				else
				{
					if (dy < 0) direct = 3;
					else direct = 2;
				}

				if (MoveBoard(board, direct))
				{
					PutRandomBlock(board);

					for (int i = 0; i < BOARD; i++)
					{
						for (int j = 0; j < BOARD; j++)
						{
							if (board[i][j] >= goal) gameWin = true;
						}
					}

					if (!CanMove(board)) gameOver = true;
				}
			}
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);
		DrawBoard(hDC, board, goal, gameStart, gameWin, gameOver);
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY:
	{
		DeleteTileBitmaps();
		PostQuitMessage(0);
		break;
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
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	WndClass.lpfnWndProc = WndProc;
	WndClass.hInstance = hInstance;
	WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	WndClass.lpszClassName = lpszClass;
	WndClass.lpszMenuName = MAKEINTRESOURCE(IDR_MENU_54);
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

	RegisterClassEx(&WndClass);
	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW, 100, 100, 620, 620, NULL, NULL, hInstance, NULL);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}
