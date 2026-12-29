#include <windows.h>
#include <random>
#include <algorithm>
#include "5-2.h"

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-3";

const int maxPastes = 5;
const int maxViews = 10;
const int timerMove = 1;
const int timerSize = 2;

enum DragMode
{
	DRAG_NONE,
	DRAG_CREATE,
	DRAG_MOVE,
	DRAG_SIZE
};

struct ViewState
{
	bool active = false;
	RECT rt{};
	double zoom = 1.0;
	bool flipH = false;
	bool flipV = false;
	bool rotate = false;
	bool reverseColor = false;
};

struct PasteState
{
	bool active = false;
	ViewState source{};
	RECT rt{};
};

void NormalizeRect(RECT& rt)
{
	if (rt.left > rt.right)
	{
		std::swap(rt.left, rt.right);
	}
	if (rt.top > rt.bottom)
	{
		std::swap(rt.top, rt.bottom);
	}
}

int RectWidth(const RECT& rt)
{
	return rt.right - rt.left;
}

int RectHeight(const RECT& rt)
{
	return rt.bottom - rt.top;
}

void ClampRectToClient(RECT& rt, const RECT& clientRt)
{
	int w = RectWidth(rt);
	int h = RectHeight(rt);

	if (rt.left < clientRt.left)
	{
		OffsetRect(&rt, clientRt.left - rt.left, 0);
	}
	if (rt.top < clientRt.top)
	{
		OffsetRect(&rt, 0, clientRt.top - rt.top);
	}
	if (rt.right > clientRt.right)
	{
		OffsetRect(&rt, clientRt.right - rt.right, 0);
	}
	if (rt.bottom > clientRt.bottom)
	{
		OffsetRect(&rt, 0, clientRt.bottom - rt.bottom);
	}

	if (RectWidth(rt) != w)
	{
		rt.right = rt.left + w;
	}
	if (RectHeight(rt) != h)
	{
		rt.bottom = rt.top + h;
	}
}

bool IsNearEdge(const RECT& rt, POINT pt)
{
	const int edge = 8;
	RECT edgeRt =
	{
		rt.right - edge,
		rt.bottom - edge,
		rt.right + edge,
		rt.bottom + edge
	};

	return PtInRect(&edgeRt, pt) != 0;
}

int RandomRange(int minValue, int maxValue)
{
	if (maxValue <= minValue)
	{
		return minValue;
	}

	return minValue + rand() % (maxValue - minValue + 1);
}

int MakeRandomNum(int count)
{
	static std::random_device rd;
	static std::mt19937 gen(rd());

	std::uniform_int_distribution<int> dis(0, count - 1);

	return dis(gen);
}


RECT MakeRandomRect(const RECT& clientRt)
{
	int clientW = RectWidth(clientRt);
	int clientH = RectHeight(clientRt);
	int w = max(80, clientW / 4);
	int h = max(80, clientH / 4);

	if (w > clientW)
	{
		w = clientW;
	}
	if (h > clientH)
	{
		h = clientH;
	}

	int x = RandomRange(clientRt.left, clientRt.right - w);
	int y = RandomRange(clientRt.top, clientRt.bottom - h);

	return { x, y, x + w, y + h };
}

void DrawBasePicture(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo, const RECT& clientRt)
{
	StretchBlt(
		destDC,
		clientRt.left,
		clientRt.top,
		RectWidth(clientRt),
		RectHeight(clientRt),
		srcDC,
		0,
		0,
		bitmapInfo.bmWidth,
		bitmapInfo.bmHeight,
		SRCCOPY
	);
}

void GetViewSourceRect(const BITMAP& bitmapInfo, const RECT& clientRt, const ViewState& view, RECT& srcRt)
{
	RECT rt = view.rt;
	int viewW = RectWidth(rt);
	int viewH = RectHeight(rt);

	double zoom = view.zoom;
	if (zoom < 0.2)
	{
		zoom = 0.2;
	}

	int srcW = (int)(bitmapInfo.bmWidth * viewW / (double)RectWidth(clientRt) / zoom);
	int srcH = (int)(bitmapInfo.bmHeight * viewH / (double)RectHeight(clientRt) / zoom);

	if (srcW < 1) srcW = 1;
	if (srcH < 1) srcH = 1;
	if (srcW > bitmapInfo.bmWidth) srcW = bitmapInfo.bmWidth;
	if (srcH > bitmapInfo.bmHeight) srcH = bitmapInfo.bmHeight;

	int centerX = (rt.left + rt.right) / 2;
	int centerY = (rt.top + rt.bottom) / 2;
	int srcCenterX = bitmapInfo.bmWidth * (centerX - clientRt.left) / RectWidth(clientRt);
	int srcCenterY = bitmapInfo.bmHeight * (centerY - clientRt.top) / RectHeight(clientRt);

	int srcX = srcCenterX - srcW / 2;
	int srcY = srcCenterY - srcH / 2;

	if (srcX < 0) srcX = 0;
	if (srcY < 0) srcY = 0;
	if (srcX + srcW > bitmapInfo.bmWidth) srcX = bitmapInfo.bmWidth - srcW;
	if (srcY + srcH > bitmapInfo.bmHeight) srcY = bitmapInfo.bmHeight - srcH;

	srcRt = { srcX, srcY, srcX + srcW, srcY + srcH };
}

void DrawCopiedPicture(
	HDC destDC,
	HDC srcDC,
	const BITMAP& bitmapInfo,
	const RECT& clientRt,
	const ViewState& sourceView,
	const RECT& destRt,
	bool drawBorder
)
{
	if (!sourceView.active || RectWidth(sourceView.rt) <= 1 || RectHeight(sourceView.rt) <= 1 ||
		RectWidth(destRt) <= 1 || RectHeight(destRt) <= 1)
	{
		return;
	}

	RECT srcRt{};
	GetViewSourceRect(bitmapInfo, clientRt, sourceView, srcRt);

	int srcX = srcRt.left;
	int srcY = srcRt.top;
	int srcW = RectWidth(srcRt);
	int srcH = RectHeight(srcRt);
	int destW = RectWidth(destRt);
	int destH = RectHeight(destRt);

	if (sourceView.rotate)
	{
		POINT pts[3];
		pts[0] = { destRt.right, destRt.top };
		pts[1] = { destRt.right, destRt.bottom };
		pts[2] = { destRt.left, destRt.top };
		PlgBlt(destDC, pts, srcDC, srcX, srcY, srcW, srcH, NULL, 0, 0);
	}
	else if (sourceView.reverseColor)
	{
		StretchBlt(destDC, destRt.left, destRt.top, destW, destH,
			srcDC, srcX, srcY, srcW, srcH, DSTINVERT);
	}
	else
	{
		int dx = destRt.left;
		int dy = destRt.top;
		int dw = destW;
		int dh = destH;
		int sx = srcX;
		int sy = srcY;
		int sw = srcW;
		int sh = srcH;

		if (sourceView.flipH)
		{
			sx = srcX + srcW ;
			sw = -srcW;
		}
		if (sourceView.flipV)
		{
			sy = srcY + srcH;
			sh = -srcH;
		}

		StretchBlt(destDC, dx, dy, dw, dh, srcDC, sx, sy, sw, sh, SRCCOPY);
	}

	if (!drawBorder)
	{
		return;
	}

	HPEN redPen = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(destDC, redPen);
	HBRUSH oldBrush = (HBRUSH)SelectObject(destDC, GetStockObject(NULL_BRUSH));

	Rectangle(destDC, destRt.left, destRt.top, destRt.right, destRt.bottom);

	SelectObject(destDC, oldBrush);
	SelectObject(destDC, oldPen);
	DeleteObject(redPen);
}

void DrawViewPicture(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo, const RECT& clientRt, const ViewState& view)
{
	DrawCopiedPicture(destDC, srcDC, bitmapInfo, clientRt, view, view.rt, true);
}

void DrawPastePicture(HDC destDC, HDC srcDC, const BITMAP& bitmapInfo, const RECT& clientRt, const PasteState& paste)
{
	if (!paste.active)
	{
		return;
	}

	DrawCopiedPicture(destDC, srcDC, bitmapInfo, clientRt, paste.source, paste.rt, true);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static HBITMAP firstBitmap = NULL;
	static HBITMAP secondBitmap = NULL;

	static bool useFirstPicture = true;
	static bool toggle_m = false;
	static bool toggle_n = false;
	static bool toggle_f = false;
	static ViewState mainView{};
	static ViewState copiedView{};
	static bool hasCopiedView = false;
	static PasteState fullPaste{};
	static ViewState doubleViews[maxViews]{};
	static PasteState pasteViews[maxPastes]{};
	static int doubleViewCount = 0;
	static int pasteCount = 0;

	static DragMode dragMode = DRAG_NONE;
	static POINT dragStart{};
	static POINT prevMouse{};
	static RECT startViewRt{};

	static int moveDx = 8;
	static int moveDy = 6;
	static int sizeDir = 1;

	switch (msg)
	{
	case WM_CREATE:
	{
		srand((unsigned int)GetTickCount64());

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

		return 0;
	}

	case WM_LBUTTONDOWN:
	{
		POINT pt = { LOWORD(lParam), HIWORD(lParam) };
		dragStart = pt;
		prevMouse = pt;
		startViewRt = mainView.rt;

		if (mainView.active && IsNearEdge(mainView.rt, pt))
		{
			dragMode = DRAG_SIZE;
		}
		else if (mainView.active && PtInRect(&mainView.rt, pt))
		{
			dragMode = DRAG_MOVE;
		}
		else
		{
			mainView.active = true;
			mainView.rt = { pt.x, pt.y, pt.x, pt.y };
			mainView.zoom = 1.0;
			mainView.flipH = false;
			mainView.flipV = false;
			mainView.rotate = false;
			dragMode = DRAG_CREATE;
		}

		SetCapture(hWnd);
		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}

	case WM_MOUSEMOVE:
	{
		if (dragMode != DRAG_NONE)
		{
			POINT pt = { LOWORD(lParam), HIWORD(lParam) };

			if (dragMode == DRAG_CREATE)
			{
				mainView.rt = { dragStart.x, dragStart.y, pt.x, pt.y };
				NormalizeRect(mainView.rt);
			}
			else if (dragMode == DRAG_MOVE)
			{
				int dx = pt.x - prevMouse.x;
				int dy = pt.y - prevMouse.y;
				OffsetRect(&mainView.rt, dx, dy);

				RECT clientRt{};
				GetClientRect(hWnd, &clientRt);
				ClampRectToClient(mainView.rt, clientRt);
			}
			else if (dragMode == DRAG_SIZE)
			{
				mainView.rt.right = pt.x;
				mainView.rt.bottom = pt.y;
				NormalizeRect(mainView.rt);
			}

			prevMouse = pt;
			InvalidateRect(hWnd, NULL, FALSE);
		}

		return 0;
	}

	case WM_LBUTTONUP:
	{
		if (dragMode != DRAG_NONE)
		{
			if (RectWidth(mainView.rt) < 8 || RectHeight(mainView.rt) < 8)
			{
				mainView.active = false;
			}

			dragMode = DRAG_NONE;
			ReleaseCapture();
			InvalidateRect(hWnd, NULL, FALSE);
		}

		return 0;
	}

	case WM_LBUTTONDBLCLK:
	{
		RECT clientRt{};
		GetClientRect(hWnd, &clientRt);

		if (doubleViewCount >= maxViews)
		{
			doubleViewCount = 0;
		}
		else
		{
			doubleViews[doubleViewCount].active = true;
			doubleViews[doubleViewCount].rt = MakeRandomRect(clientRt);
			doubleViews[doubleViewCount].zoom = 1.0;
			++doubleViewCount;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}

	case WM_CHAR:
	{
		RECT clientRt{};
		GetClientRect(hWnd, &clientRt);

		if (!mainView.active && wParam != 'q' && wParam != 'Q' &&
			wParam != '1' && wParam != '2')
		{
			mainView.active = true;
			mainView.rt = MakeRandomRect(clientRt);
		}

		switch (wParam)
		{
		case '1':
			useFirstPicture = true;
			break;

		case '2':
			useFirstPicture = false;
			break;

		case 'e':
			mainView.zoom += 0.2;
			if (mainView.zoom > 3.0)
			{
				mainView.zoom = 1.0;
			}
			break;

		case 's':
			mainView.zoom -= 0.2;
			if (mainView.zoom < 0.4)
			{
				mainView.zoom = 1.0;
			}
			break;

		case 'b':
		case 'B':
			mainView.zoom = 1.0;
			mainView.flipH = false;
			mainView.flipV = false;
			mainView.rotate = false;
			break;

		case 'c':
		case 'C':
			if (mainView.active)
			{
				copiedView = mainView;
				hasCopiedView = true;
			}
			break;

		case 'p':
		case 'P':
		{
			if (!hasCopiedView)
			{
				MessageBox(hWnd, TEXT("Copy a magnifier first."), TEXT("Paste Error"), MB_OK);
				break;
			}

			int w = max(20, RectWidth(copiedView.rt) / 2);
			int h = max(20, RectHeight(copiedView.rt) / 2);
			int x = RandomRange(clientRt.left, max(clientRt.left, clientRt.right - w));
			int y = RandomRange(clientRt.top, max(clientRt.top, clientRt.bottom - h));

			PasteState paste;
			paste.active = true;
			paste.source = copiedView;
			paste.rt = { x, y, x + w, y + h };

			if (pasteCount < maxPastes)
			{
				pasteViews[pasteCount++] = paste;
			}
			else
			{
				pasteViews[MakeRandomNum(maxPastes)] = paste;
			}
			break;
		}

		case 'f':
		case 'F':
			if (!toggle_f)
			{
				toggle_f = !toggle_f;
				if (hasCopiedView)
				{
					fullPaste.active = true;
					fullPaste.source = copiedView;
					fullPaste.rt = clientRt;
				}
				else if (mainView.active)
				{
					fullPaste.active = true;
					fullPaste.source = mainView;
					fullPaste.rt = clientRt;
				}
			}
			else
			{
				toggle_f = !toggle_f;
				fullPaste.active = false;
			}
			break;

		case 'h':
		case 'H':
			for (int i = 0; i < pasteCount; ++i) {
				if (pasteViews[i].active)
				{
					pasteViews[i].source.flipH = !pasteViews[i].source.flipH;
				}
			}
			break;

		case 'v':
		case 'V':
			for (int i = 0; i < pasteCount; ++i) {
				if (pasteViews[i].active)
				{
					pasteViews[i].source.flipV = !pasteViews[i].source.flipV;
				}
			}
			break;

		case 'm':
		case 'M':
			if (!toggle_m)
			{
				toggle_m = !toggle_m;
				SetTimer(hWnd, timerMove, 20, NULL);
			}
			else
			{
				toggle_m = !toggle_m;
				KillTimer(hWnd, timerMove);
			}
			break;

		case 'n':
		case 'N':
			if (!toggle_n)
			{
				toggle_n = !toggle_n;
				SetTimer(hWnd, timerSize, 20, NULL);
			}
			else
			{
				toggle_n = !toggle_n;
				KillTimer(hWnd, timerSize);
			}
			break;

		case 'i':
		case 'I':
			mainView.reverseColor = !mainView.reverseColor;
			break;

		case 'r':
		case 'R':
			mainView.active = false;
			hasCopiedView = false;
			fullPaste.active = false;
			doubleViewCount = 0;
			pasteCount = 0;
			KillTimer(hWnd, timerMove);
			KillTimer(hWnd, timerSize);
			break;

		case 'q':
		case 'Q':
			DestroyWindow(hWnd);
			break;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}

	case WM_KEYDOWN:
	{
		if (mainView.active)
		{
			int dx = 0;
			int dy = 0;

			switch (wParam)
			{
			case VK_LEFT:
				dx = -10;
				break;
			case VK_RIGHT:
				dx = 10;
				break;
			case VK_UP:
				dy = -10;
				break;
			case VK_DOWN:
				dy = 10;
				break;
			}

			if (dx != 0 || dy != 0)
			{
				RECT oldRt = mainView.rt;
				RECT clientRt{};

				OffsetRect(&mainView.rt, dx, dy);
				GetClientRect(hWnd, &clientRt);
				ClampRectToClient(mainView.rt, clientRt);

				dx = mainView.rt.left - oldRt.left;
				dy = mainView.rt.top - oldRt.top;

				for (int i = 0; i < pasteCount; ++i)
				{
					if (pasteViews[i].active)
					{
						OffsetRect(&pasteViews[i].rt, dx, dy);
						OffsetRect(&pasteViews[i].source.rt, dx, dy);
					}
				}

				if (fullPaste.active)
				{
					OffsetRect(&fullPaste.source.rt, dx, dy);
				}

				InvalidateRect(hWnd, NULL, FALSE);
			}
		}

		return 0;
	}

	case WM_TIMER:
	{
		RECT clientRt{};
		GetClientRect(hWnd, &clientRt);

		if (wParam == timerMove && mainView.active)
		{
			OffsetRect(&mainView.rt, moveDx, moveDy);
			for (int i = 0; i < pasteCount; ++i) {
				pasteViews[i].source.rt = mainView.rt;
			}
			if (mainView.rt.left <= clientRt.left || mainView.rt.right >= clientRt.right)
			{
				moveDx = -moveDx;
			}
			if (mainView.rt.top <= clientRt.top || mainView.rt.bottom >= clientRt.bottom)
			{
				moveDy = -moveDy;
			}

			ClampRectToClient(mainView.rt, clientRt);
		}
		else if (wParam == timerSize && mainView.active)
		{
			InflateRect(&mainView.rt, sizeDir * 4, sizeDir * 4);

			if (RectWidth(mainView.rt) > RectWidth(clientRt) * 2 / 3 ||
				RectHeight(mainView.rt) > RectHeight(clientRt) * 2 / 3 ||
				RectWidth(mainView.rt) < 60 ||
				RectHeight(mainView.rt) < 60)
			{
				sizeDir = -sizeDir;
			}

			ClampRectToClient(mainView.rt, clientRt);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		return 0;
	}

	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);
		int clientW = RectWidth(rt);
		int clientH = RectHeight(rt);

		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, clientW, clientH);
		HBITMAP oldMemBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		HBITMAP currentBitmap = useFirstPicture ? firstBitmap : secondBitmap;

		if (currentBitmap != NULL)
		{
			HDC imageDC = CreateCompatibleDC(hDC);
			HBITMAP oldImageBitmap = (HBITMAP)SelectObject(imageDC, currentBitmap);

			BITMAP bitmapInfo{};
			GetObject(currentBitmap, sizeof(BITMAP), &bitmapInfo);

			DrawBasePicture(memDC, imageDC, bitmapInfo, rt);

			DrawPastePicture(memDC, imageDC, bitmapInfo, rt, fullPaste);

			HDC sourceDC = imageDC;
			BITMAP sourceBitmapInfo = bitmapInfo;
			HDC composedDC = NULL;
			HBITMAP composedBitmap = NULL;
			HBITMAP oldComposedBitmap = NULL;

			if (fullPaste.active)
			{
				composedDC = CreateCompatibleDC(hDC);
				composedBitmap = CreateCompatibleBitmap(hDC, clientW, clientH);
				oldComposedBitmap = (HBITMAP)SelectObject(composedDC, composedBitmap);
				BitBlt(composedDC, 0, 0, clientW, clientH, memDC, 0, 0, SRCCOPY);

				sourceDC = composedDC;
				sourceBitmapInfo.bmWidth = clientW;
				sourceBitmapInfo.bmHeight = clientH;
			}

			for (int i = 0; i < pasteCount; ++i)
			{
				DrawPastePicture(memDC, sourceDC, sourceBitmapInfo, rt, pasteViews[i]);
			}

			for (int i = 0; i < doubleViewCount; ++i)
			{
				DrawViewPicture(memDC, sourceDC, sourceBitmapInfo, rt, doubleViews[i]);
			}

			DrawViewPicture(memDC, sourceDC, sourceBitmapInfo, rt, mainView);

			if (composedDC != NULL)
			{
				SelectObject(composedDC, oldComposedBitmap);
				DeleteObject(composedBitmap);
				DeleteDC(composedDC);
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
		return 0;
	}

	case WM_DESTROY:
	{
		KillTimer(hWnd, timerMove);
		KillTimer(hWnd, timerSize);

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
		700,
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
