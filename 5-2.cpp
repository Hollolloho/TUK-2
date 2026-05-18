#include <windows.h>
#include <algorithm>
#include <random>
#include "5-2.h"

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-2";

const int pictureCnt = 2;
const int maxPicture = 25;
const int timerId = 1;
const int moveSpeed = 12;

enum SplitMode
{
	SPLIT_GRID,
	SPLIT_VERTICAL,
	SPLIT_HORIZONTAL
};

static HBITMAP firstBitmap = NULL;
static HBITMAP secondBitmap = NULL;

static RECT clientRt{};
static RECT slotRt[maxPicture]{};
static RECT imageRt[maxPicture]{};

static int pieceOrder[maxPicture]{};
static int removedPieces[maxPicture]{};

static int separateCount = 3;
static int rows = 3;
static int cols = 3;
static int pieceCount = 9;
static int emptyIndex = 8;
static int removedCount = 0;

static SplitMode splitMode = SPLIT_GRID;

static bool choosePicture[pictureCnt]{};
static bool allPicture = true;
static bool mouseDown = false;
static bool animationStarted = false;
static bool emptySpace = true;

static int downSlot = -1;
static int selectedSlot = -1;
static int movingSlot = -1;
static int moveDirX = 0;
static int moveDirY = 0;

static POINT prevMouse{};

void GetSplitSize(int separateCount, SplitMode splitMode, int& rows, int& cols)
{
	if (splitMode == SPLIT_VERTICAL)
	{
		rows = 1;
		cols = separateCount;
	}
	else if (splitMode == SPLIT_HORIZONTAL)
	{
		rows = separateCount;
		cols = 1;
	}
	else
	{
		rows = separateCount;
		cols = separateCount;
	}
}

int MakeRandomNum(int count)
{
	static std::random_device rd;
	static std::mt19937 gen(rd());

	std::uniform_int_distribution<int> dis(0, count - 1);

	return dis(gen);
}

void MakeImageRect(RECT slotRt[], RECT imageRt[], const RECT& clientRt, int rows, int cols)
{
	int clientW = clientRt.right - clientRt.left;
	int clientH = clientRt.bottom - clientRt.top;
	int index = 0;

	for (int y = 0; y < rows; ++y)
	{
		for (int x = 0; x < cols; ++x)
		{
			slotRt[index].left = clientRt.left + clientW * x / cols;
			slotRt[index].top = clientRt.top + clientH * y / rows;
			slotRt[index].right = clientRt.left + clientW * (x + 1) / cols;
			slotRt[index].bottom = clientRt.top + clientH * (y + 1) / rows;

			imageRt[index] = slotRt[index];

			++index;
		}
	}
}

void InitPuzzle(int pieceOrder[], RECT imageRt[], const RECT slotRt[], int pieceCount, int& emptyIndex)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		pieceOrder[i] = i;
		imageRt[i] = slotRt[i];
	}

	emptyIndex = pieceCount - 1;
	pieceOrder[emptyIndex] = -1;
}

void ShufflePuzzle(int pieceOrder[], RECT imageRt[], const RECT slotRt[], int pieceCount, int& emptyIndex)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		pieceOrder[i] = i;
		imageRt[i] = slotRt[i];
	}

	pieceOrder[pieceCount - 1] = -1;

	static std::random_device rd;
	static std::mt19937 gen(rd());

	std::shuffle(pieceOrder, pieceOrder + pieceCount, gen);

	for (int i = 0; i < pieceCount; ++i)
	{
		if (pieceOrder[i] == -1)
		{
			emptyIndex = i;
			break;
		}
	}
}

void ShuffleFullPuzzle(int pieceOrder[], RECT imageRt[], const RECT slotRt[], int pieceCount, int& emptyIndex)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		pieceOrder[i] = i;
		imageRt[i] = slotRt[i];
	}

	static std::random_device rd;
	static std::mt19937 gen(rd());

	std::shuffle(pieceOrder, pieceOrder + pieceCount, gen);
	emptyIndex = -1;
}

bool IsPuzzleComplete(const int pieceOrder[], int pieceCount)
{
	for (int i = 0; i < pieceCount - 1; ++i)
	{
		if (pieceOrder[i] != i)
		{
			return false;
		}
	}

	if (pieceOrder[pieceCount - 1] != -1)
	{
		return false;
	}

	return true;
}

bool IsFullPuzzleComplete(const int pieceOrder[], int pieceCount)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		if (pieceOrder[i] != i)
		{
			return false;
		}
	}

	return true;
}

int FindSlotFromPoint(const RECT slotRt[], int pieceCount, POINT pt)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		if (PtInRect(&slotRt[i], pt))
		{
			return i;
		}
	}

	return -1;
}

bool IsNeighborSlot(int slot, int emptyIndex, int rows, int cols)
{
	int slotX = slot % cols;
	int slotY = slot / cols;

	int emptyX = emptyIndex % cols;
	int emptyY = emptyIndex / cols;

	int dx = slotX - emptyX;
	int dy = slotY - emptyY;

	if (dx == 0 && (dy == 1 || dy == -1))
	{
		return true;
	}

	if (dy == 0 && (dx == 1 || dx == -1))
	{
		return true;
	}

	return false;
}

void GetMoveDirectionToEmpty(int slot, int emptyIndex, int cols, int& moveDirX, int& moveDirY)
{
	int slotX = slot % cols;
	int slotY = slot / cols;

	int emptyX = emptyIndex % cols;
	int emptyY = emptyIndex / cols;

	moveDirX = 0;
	moveDirY = 0;

	if (slotX < emptyX)
	{
		moveDirX = 1;
	}
	else if (slotX > emptyX)
	{
		moveDirX = -1;
	}
	else if (slotY < emptyY)
	{
		moveDirY = 1;
	}
	else if (slotY > emptyY)
	{
		moveDirY = -1;
	}
}

bool IsArrivedAtEmpty(const RECT& movingRt, const RECT& emptyRt, int moveDirX, int moveDirY)
{
	RECT crossRt{};

	if (IntersectRect(&crossRt, &movingRt, &emptyRt))
	{
		if (moveDirX > 0)
		{
			return movingRt.right >= emptyRt.right;
		}
		else if (moveDirX < 0)
		{
			return movingRt.left <= emptyRt.left;
		}
		else if (moveDirY > 0)
		{
			return movingRt.bottom >= emptyRt.bottom;
		}
		else if (moveDirY < 0)
		{
			return movingRt.top <= emptyRt.top;
		}
	}

	return false;
}

void RebuildRects()
{
	GetSplitSize(separateCount, splitMode, rows, cols);
	pieceCount = rows * cols;
	MakeImageRect(slotRt, imageRt, clientRt, rows, cols);
}

void ResetMoveState(HWND hWnd)
{
	mouseDown = false;
	animationStarted = false;
	movingSlot = -1;
	downSlot = -1;
	selectedSlot = -1;
	moveDirX = 0;
	moveDirY = 0;
	removedCount = 0;

	KillTimer(hWnd, timerId);
}

void StartPuzzle(HWND hWnd)
{
	allPicture = false;

	ResetMoveState(hWnd);
	RebuildRects();
	if (emptySpace)
	{
		ShufflePuzzle(pieceOrder, imageRt, slotRt, pieceCount, emptyIndex);
	}
	else
	{
		ShuffleFullPuzzle(pieceOrder, imageRt, slotRt, pieceCount, emptyIndex);
	}

}

void ShowFullPicture(HWND hWnd)
{
	allPicture = true;

	ResetMoveState(hWnd);
	RebuildRects();
	InitPuzzle(pieceOrder, imageRt, slotRt, pieceCount, emptyIndex);
}

bool BeginMove(HWND hWnd, int slot)
{
	if (!emptySpace)
	{
		return false;
	}

	if (slot < 0 || slot >= pieceCount)
	{
		return false;
	}

	if (pieceOrder[slot] == -1)
	{
		return false;
	}

	if (!IsNeighborSlot(slot, emptyIndex, rows, cols))
	{
		return false;
	}

	movingSlot = slot;

	GetMoveDirectionToEmpty(movingSlot, emptyIndex, cols, moveDirX, moveDirY);

	SetTimer(hWnd, timerId, 15, NULL);

	return true;
}

void FinishMove(HWND hWnd)
{
	pieceOrder[emptyIndex] = pieceOrder[movingSlot];
	pieceOrder[movingSlot] = -1;

	imageRt[movingSlot] = slotRt[movingSlot];
	imageRt[emptyIndex] = slotRt[emptyIndex];

	emptyIndex = movingSlot;

	movingSlot = -1;
	moveDirX = 0;
	moveDirY = 0;
	mouseDown = false;
	animationStarted = false;

	KillTimer(hWnd, timerId);
	ReleaseCapture();

	if (removedCount == 0 && IsPuzzleComplete(pieceOrder, pieceCount))
	{
		MessageBox(hWnd, TEXT("Puzzle complete!"), TEXT("Game End"), MB_OK);
		allPicture = true;
	}
}

void SwapSlots(HWND hWnd, int firstSlot, int secondSlot)
{
	if (firstSlot < 0 || firstSlot >= pieceCount ||
		secondSlot < 0 || secondSlot >= pieceCount ||
		firstSlot == secondSlot)
	{
		return;
	}

	std::swap(pieceOrder[firstSlot], pieceOrder[secondSlot]);
	imageRt[firstSlot] = slotRt[firstSlot];
	imageRt[secondSlot] = slotRt[secondSlot];

	if (IsFullPuzzleComplete(pieceOrder, pieceCount))
	{
		MessageBox(hWnd, TEXT("Puzzle complete!"), TEXT("Game End"), MB_OK);
		allPicture = true;
	}
}

void DrawFullPicture(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo, const RECT& rt)
{
	StretchBlt(
		destDC,
		rt.left,
		rt.top,
		rt.right - rt.left,
		rt.bottom - rt.top,
		srcDC,
		0,
		0,
		bitmapInfo.bmWidth,
		bitmapInfo.bmHeight,
		SRCCOPY
	);
}

void DrawOneTile(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo, int rows, int cols, int piece, const RECT& destRt)
{
	int srcCol = piece % cols;
	int srcRow = piece / cols;

	int srcX = bitmapInfo.bmWidth * srcCol / cols;
	int srcY = bitmapInfo.bmHeight * srcRow / rows;
	int srcRight = bitmapInfo.bmWidth * (srcCol + 1) / cols;
	int srcBottom = bitmapInfo.bmHeight * (srcRow + 1) / rows;

	StretchBlt(
		destDC,
		destRt.left,
		destRt.top,
		destRt.right - destRt.left,
		destRt.bottom - destRt.top,
		srcDC,
		srcX,
		srcY,
		srcRight - srcX,
		srcBottom - srcY,
		SRCCOPY
	);

	HBRUSH oldBrush = (HBRUSH)SelectObject(destDC, GetStockObject(NULL_BRUSH));

	Rectangle(destDC, destRt.left, destRt.top, destRt.right, destRt.bottom);

	SelectObject(destDC, oldBrush);
}

void DrawPuzzlePicture(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo,
	int rows, int cols, int pieceCount, const int pieceOrder[],
	const RECT slotRt[], const RECT imageRt[], int movingSlot)
{
	for (int i = 0; i < pieceCount; ++i)
	{
		if (pieceOrder[i] == -1)
		{
			HBRUSH oldBrush = (HBRUSH)SelectObject(destDC, GetStockObject(NULL_BRUSH));

			Rectangle(destDC, slotRt[i].left, slotRt[i].top, slotRt[i].right, slotRt[i].bottom);

			SelectObject(destDC, oldBrush);
			continue;
		}

		if (i == movingSlot)
		{
			continue;
		}

		DrawOneTile(destDC, srcDC, bitmapInfo, rows, cols, pieceOrder[i], imageRt[i]);
	}

	if (movingSlot >= 0 && pieceOrder[movingSlot] != -1)
	{
		DrawOneTile(destDC, srcDC, bitmapInfo, rows, cols, pieceOrder[movingSlot], imageRt[movingSlot]);

		HPEN selectPen = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
		HPEN oldPen = (HPEN)SelectObject(destDC, selectPen);
		HBRUSH oldBrush = (HBRUSH)SelectObject(destDC, GetStockObject(NULL_BRUSH));

		Rectangle(
			destDC,
			imageRt[movingSlot].left + 1,
			imageRt[movingSlot].top + 1,
			imageRt[movingSlot].right - 1,
			imageRt[movingSlot].bottom - 1
		);

		SelectObject(destDC, oldBrush);
		SelectObject(destDC, oldPen);
		DeleteObject(selectPen);
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static bool toggle_f = false;

	switch (msg)
	{
	case WM_CREATE:
	{
		firstBitmap = (HBITMAP)LoadImage(g_hInst, MAKEINTRESOURCE(IDB_BITMAP2), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
		secondBitmap = (HBITMAP)LoadImage(g_hInst, MAKEINTRESOURCE(IDB_BITMAP1), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);

		if (firstBitmap == NULL)
		{
			firstBitmap = (HBITMAP)LoadImage(NULL, TEXT("cat.bmp"), IMAGE_BITMAP, 0, 0,
				LR_LOADFROMFILE | LR_CREATEDIBSECTION);
		}

		if (secondBitmap == NULL)
		{
			secondBitmap = (HBITMAP)LoadImage(NULL, TEXT("fox.bmp"), IMAGE_BITMAP, 0, 0,
				LR_LOADFROMFILE | LR_CREATEDIBSECTION);
		}

		choosePicture[0] = true;
		choosePicture[1] = false;

		GetClientRect(hWnd, &clientRt);

		RebuildRects();
		InitPuzzle(pieceOrder, imageRt, slotRt, pieceCount, emptyIndex);

		break;
	}

	case WM_SIZE:
	{
		GetClientRect(hWnd, &clientRt);

		RebuildRects();

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case ID_PICTURE_1:
		{
			choosePicture[0] = true;
			choosePicture[1] = false;

			ShowFullPicture(hWnd);
			break;
		}

		case ID_PICTURE_2:
		{
			choosePicture[0] = false;
			choosePicture[1] = true;

			ShowFullPicture(hWnd);
			break;
		}

		case ID_SEPARATE_3:
		{
			separateCount = 3;
			splitMode = SPLIT_GRID;
			emptySpace = true;

			StartPuzzle(hWnd);
			break;
		}

		case ID_SEPARATE_4:
		{
			separateCount = 4;
			splitMode = SPLIT_GRID;
			emptySpace = true;

			StartPuzzle(hWnd);
			break;
		}

		case ID_SEPARATE_5:
		{
			separateCount = 5;
			splitMode = SPLIT_GRID;
			emptySpace = true;

			StartPuzzle(hWnd);
			break;
		}

		case ID_GAME_START:
		{
			StartPuzzle(hWnd);
			break;
		}

		case ID_GAME_ALLPICTURE:
		{
			ShowFullPicture(hWnd);
			break;
		}

		case ID_GAME_END:
		{
			DestroyWindow(hWnd);
			break;
		}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_CHAR:
	{
		switch (wParam)
		{
		case 's':
		case 'S':
		{
			StartPuzzle(hWnd);
			break;
		}

		case 'f':
		case 'F':
		{
			if (!toggle_f)
			{
				toggle_f = !toggle_f;
			}
			else
			{
				toggle_f = !toggle_f;
			}
			break;
		}

		case 'v':
		case 'V':
		{
			splitMode = SPLIT_VERTICAL;
			emptySpace = false;
			StartPuzzle(hWnd);
			break;
		}

		case 'h':
		case 'H':
		{
			splitMode = SPLIT_HORIZONTAL;
			emptySpace = false;
			StartPuzzle(hWnd);
			break;
		}

		case 'q':
		case 'Q':
		{
			DestroyWindow(hWnd);
			break;
		}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_LBUTTONDOWN:
	{
		if (!allPicture && movingSlot < 0)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			downSlot = FindSlotFromPoint(slotRt, pieceCount, pt);
			prevMouse = pt;

			mouseDown = true;
			animationStarted = false;

			SetCapture(hWnd);
		}

		break;
	}

	case WM_MOUSEMOVE:
	{
		if (!allPicture && emptySpace && mouseDown && movingSlot < 0)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			int dirX = 0;
			int dirY = 0;

			if (pt.x > prevMouse.x)
			{
				dirX = 1;
			}
			else if (pt.x < prevMouse.x)
			{
				dirX = -1;
			}

			if (pt.y > prevMouse.y)
			{
				dirY = 1;
			}
			else if (pt.y < prevMouse.y)
			{
				dirY = -1;
			}

			int candidate = -1;

			if (downSlot >= 0 && pieceOrder[downSlot] != -1 &&
				IsNeighborSlot(downSlot, emptyIndex, rows, cols))
			{
				int requiredX = 0;
				int requiredY = 0;

				GetMoveDirectionToEmpty(downSlot, emptyIndex, cols, requiredX, requiredY);

				if ((requiredX != 0 && dirX == requiredX) ||
					(requiredY != 0 && dirY == requiredY))
				{
					candidate = downSlot;
				}
			}

			if (candidate >= 0 && pieceOrder[candidate] != -1)
			{
				if (BeginMove(hWnd, candidate))
				{
					animationStarted = true;
				}
			}

			prevMouse = pt;
		}

		break;
	}

	case WM_LBUTTONDBLCLK:
	{
		if (!allPicture && emptySpace && movingSlot < 0)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			int slot = FindSlotFromPoint(slotRt, pieceCount, pt);

			if (slot >= 0)
			{
				if (BeginMove(hWnd, slot))
				{
					animationStarted = true;
				}
			}
		}

		break;
	}

	case WM_LBUTTONUP:
	{
		if (!allPicture)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			int upSlot = FindSlotFromPoint(slotRt, pieceCount, pt);

			if (!emptySpace && !animationStarted && movingSlot < 0 &&
				downSlot >= 0 && upSlot >= 0)
			{
				if (downSlot != upSlot)
				{
					SwapSlots(hWnd, downSlot, upSlot);
					selectedSlot = -1;
				}
				else if (selectedSlot < 0)
				{
					selectedSlot = upSlot;
				}
				else
				{
					SwapSlots(hWnd, selectedSlot, upSlot);
					selectedSlot = -1;
				}
			}
			else if (emptySpace && !animationStarted && movingSlot < 0 && downSlot == upSlot &&
				upSlot >= 0 && pieceOrder[upSlot] == -1)
			{
				if (removedCount > 0)
				{
					--removedCount;
					pieceOrder[upSlot] = removedPieces[removedCount];

					if (upSlot == emptyIndex)
					{
						for (int i = 0; i < pieceCount; ++i)
						{
							if (pieceOrder[i] == -1)
							{
								emptyIndex = i;
								break;
							}
						}
					}
				}
				else
				{
					MessageBox(hWnd, TEXT("No picture to add."), TEXT("Error"), MB_OK);
				}
			}

			mouseDown = false;
			downSlot = -1;

			if (movingSlot < 0)
			{
				ReleaseCapture();
			}

			InvalidateRect(hWnd, NULL, FALSE);
		}

		break;
	}

	case WM_RBUTTONDOWN:
	{
		if (!allPicture && emptySpace && movingSlot < 0)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			int slot = FindSlotFromPoint(slotRt, pieceCount, pt);

			if (slot >= 0 && pieceOrder[slot] != -1 && removedCount < maxPicture)
			{
				removedPieces[removedCount] = pieceOrder[slot];
				++removedCount;

				pieceOrder[slot] = -1;
				imageRt[slot] = slotRt[slot];

				emptyIndex = slot;
			}

			InvalidateRect(hWnd, NULL, FALSE);
		}

		break;
	}

	case WM_TIMER:
	{
		if (wParam == timerId && movingSlot >= 0)
		{
			OffsetRect(
				&imageRt[movingSlot],
				moveDirX * moveSpeed,
				moveDirY * moveSpeed
			);

			if (IsArrivedAtEmpty(imageRt[movingSlot], slotRt[emptyIndex], moveDirX, moveDirY))
			{
				FinishMove(hWnd);
			}

			InvalidateRect(hWnd, NULL, FALSE);
		}

		break;
	}

	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		int clientW = rt.right - rt.left;
		int clientH = rt.bottom - rt.top;

		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, clientW, clientH);
		HBITMAP oldMemBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		HBITMAP currentBitmap = NULL;

		if (choosePicture[0])
		{
			currentBitmap = firstBitmap;
		}
		else if (choosePicture[1])
		{
			currentBitmap = secondBitmap;
		}

		if (currentBitmap != NULL)
		{
			HDC imageDC = CreateCompatibleDC(hDC);
			HBITMAP oldImageBitmap = (HBITMAP)SelectObject(imageDC, currentBitmap);

			BITMAP bitmapInfo{};
			GetObject(currentBitmap, sizeof(BITMAP), &bitmapInfo);

			if (allPicture)
			{
				DrawFullPicture(memDC, imageDC, bitmapInfo, rt);
			}
			else
			{
				if (!toggle_f)
				{
					DrawPuzzlePicture(
						memDC,
						imageDC,
						bitmapInfo,
						rows,
						cols,
						pieceCount,
						pieceOrder,
						slotRt,
						imageRt,
						movingSlot
					);
		
				}
				else
				{
					DrawFullPicture(memDC, imageDC, bitmapInfo, rt);
				}
			}

			SelectObject(imageDC, oldImageBitmap);
			DeleteDC(imageDC);
		}
		else
		{
			DrawText(memDC, TEXT("Bitmap load failed"), -1, &rt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		}

		BitBlt(hDC, 0, 0, clientW, clientH, memDC, 0, 0, SRCCOPY);

		SelectObject(memDC, oldMemBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		KillTimer(hWnd, timerId);

		if (firstBitmap != NULL)
		{
			DeleteObject(firstBitmap);
			firstBitmap = NULL;
		}

		if (secondBitmap != NULL)
		{
			DeleteObject(secondBitmap);
			secondBitmap = NULL;
		}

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
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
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
		100,
		100,
		800,
		800,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}
