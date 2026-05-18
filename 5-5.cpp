#include <windows.h>
#include <atlimage.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-3";

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static CImage backGround;
	static CImage playerGorani1;
	static CImage playerGorani2;
	static CImage rotateGorani1;
	static CImage rotateGorani2;
	static CImage rotateGorani3;
	static CImage rotateGorani4;
	static CImage grassImage;
	static CImage chiwawa1;

	static RECT grassRect{};
	static RECT playerRect{};
	static RECT chiwawaRect{};

	static bool createGrass = false;
	static bool createChiwawa = false;
	static bool moveImage = false;
	static bool rotateMode = false;
	static bool hoverChiwawa = false;
	static bool leftMouseGrass = false;

	static int chiwawaIndex = 0;
	static int rotateIndex = 0;
	static int mx{};
	static int my{};
	static int speed = 5;
	static int dirX = 1;
	static int dirY = 1;
	switch (msg)
	{
	case WM_CREATE:
	{
		backGround.Load(TEXT("image\\backGroundGorani.png"));
		playerGorani1.Load(TEXT("image\\MoveGorani1.png"));
		playerGorani2.Load(TEXT("image\\MoveGorani2.png"));

		rotateGorani1.Load(TEXT("image\\rotateGorani1.png"));
		rotateGorani2.Load(TEXT("image\\rotateGorani2.png"));
		rotateGorani3.Load(TEXT("image\\rotateGorani3.png"));
		rotateGorani4.Load(TEXT("image\\rotateGorani4.png"));

		grassImage.Load(TEXT("image\\grass.png"));
		chiwawa1.Load(TEXT("image\\chiwawa1.png"));

		playerRect.left = 380;
		playerRect.top = 380;
		playerRect.right = playerRect.left + playerGorani1.GetWidth();
		playerRect.bottom = playerRect.top + playerGorani1.GetHeight();
		SetTimer(hWnd, 1, 60, NULL);
		break;
	}
	case WM_CHAR:
	{
		switch (wParam)
		{
		case 'r':
		{
			playerRect.left = 380;
			playerRect.top = 380;
			playerRect.right = playerRect.left + playerGorani1.GetWidth();
			playerRect.bottom = playerRect.top + playerGorani1.GetHeight();
			SetTimer(hWnd, 1, 60, NULL);
			speed = 5;
			createGrass = false;
			createChiwawa = false;
			moveImage = false;
			rotateMode = false;
			hoverChiwawa = false;
			break;
		}
		case 'q':
			DestroyWindow(hWnd);
			break;
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_OEM_PLUS:
		{
			speed += 5;
			break;
		}
		case VK_OEM_MINUS:
		{
			speed -= 3;
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONDOWN:
	{
		int lmx = LOWORD(lParam);
		int lmy = HIWORD(lParam);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		POINT pt{ lmx, lmy };

		if (PtInRect(&playerRect, pt))
		{
			rotateMode = true;
			rotateIndex = 0;
		}
		else if (createChiwawa && PtInRect(&chiwawaRect, pt))
		{
			hoverChiwawa = true;
			leftMouseGrass = true;
			SetCapture(hWnd);
		}
		else if (PtInRect(&rt, pt))
		{
			int halfW = chiwawa1.GetWidth() / 2;
			int halfH = chiwawa1.GetHeight() / 2;

			chiwawaRect.left = lmx - halfW;
			chiwawaRect.right = lmx + halfW;
			chiwawaRect.top = lmy - halfH;
			chiwawaRect.bottom = lmy + halfH;

			createChiwawa = true;
			hoverChiwawa = true;
			leftMouseGrass = true;

			SetCapture(hWnd);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_MOUSEMOVE:
	{
		if (!hoverChiwawa) break;

		int gMx = LOWORD(lParam);
		int gMy = HIWORD(lParam);

		int halfW = chiwawa1.GetWidth() / 2;
		int halfH = chiwawa1.GetHeight() / 2;

		chiwawaRect.left = gMx - halfW;
		chiwawaRect.right = gMx + halfW;
		chiwawaRect.top = gMy - halfH;
		chiwawaRect.bottom = gMy + halfH;

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONUP:
	{
		if (hoverChiwawa)
		{
			hoverChiwawa = false;

			if (leftMouseGrass)
			{
				createChiwawa = false;
				leftMouseGrass = false;
				dirX = (rand() % 2 == 0) ? -1 : 1;
				dirY = (rand() % 2 == 0) ? -1 : 1;
			}

			ReleaseCapture();
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_RBUTTONDOWN:
	{
		mx = LOWORD(lParam);
		my = HIWORD(lParam);

		POINT pt = { mx, my };

		RECT rt{};
		GetClientRect(hWnd, &rt);

		if (PtInRect(&rt, pt))
		{
			int grassWidth = grassImage.GetWidth();
			int grassHeight = grassImage.GetHeight();

			grassRect = { mx, my, mx + grassWidth, my + grassHeight };

			createGrass = true;
			hoverChiwawa = false;
			leftMouseGrass = false;
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_TIMER:
	{
		if (rotateMode)
		{
			rotateIndex++;
			if (rotateIndex >= 4)
			{
				rotateIndex = 0;
				rotateMode = false;
			}
		}

		int playerCenterX = (playerRect.left + playerRect.right) / 2;
		int playerCenterY = (playerRect.top + playerRect.bottom) / 2;

		int grassCenterX = (grassRect.left + grassRect.right) / 2;
		int grassCenterY = (grassRect.top + grassRect.bottom) / 2;

		int dx = grassCenterX - playerCenterX;
		int dy = grassCenterY - playerCenterY;
		RECT clientRect{};
		RECT compareRect{};
		GetClientRect(hWnd, &clientRect);

		// 플레이어 이동
		// 플레이어 이동
		if (createGrass)
		{
			if (IntersectRect(&compareRect, &playerRect, &grassRect))
			{
				createGrass = false;
				speed += 5;
			}
			else
			{
				int grassCenterX = (grassRect.left + grassRect.right) / 2;
				int grassCenterY = (grassRect.top + grassRect.bottom) / 2;

				int dx = grassCenterX - playerCenterX;
				int dy = grassCenterY - playerCenterY;

				if (dx < -speed)
				{
					OffsetRect(&playerRect, -speed, 0);
				}
				else if (dx > speed)
				{
					OffsetRect(&playerRect, speed, 0);
				}
				else
				{
					OffsetRect(&playerRect, dx, 0);
				}

				if (dy < -speed)
				{
					OffsetRect(&playerRect, 0, -speed);
				}
				else if (dy > speed)
				{
					OffsetRect(&playerRect, 0, speed);
				}
				else
				{
					OffsetRect(&playerRect, 0, dy);
				}

				moveImage = !moveImage;
			}
		}
		else if (createChiwawa)
		{
			if (IntersectRect(&compareRect, &playerRect, &chiwawaRect))
			{
				createChiwawa = false;

				// 게임을 바로 끄고 싶으면 유지
				DestroyWindow(hWnd);
			}
			else
			{
				int chiwawaCenterX = (chiwawaRect.left + chiwawaRect.right) / 2;
				int chiwawaCenterY = (chiwawaRect.top + chiwawaRect.bottom) / 2;

				int dx = chiwawaCenterX - playerCenterX;
				int dy = chiwawaCenterY - playerCenterY;

				if (dx < -speed)
				{
					OffsetRect(&playerRect, -speed, 0);
				}
				else if (dx > speed)
				{
					OffsetRect(&playerRect, speed, 0);
				}
				else
				{
					OffsetRect(&playerRect, dx, 0);
				}

				if (dy < -speed)
				{
					OffsetRect(&playerRect, 0, -speed);
				}
				else if (dy > speed)
				{
					OffsetRect(&playerRect, 0, speed);
				}
				else
				{
					OffsetRect(&playerRect, 0, dy);
				}

				moveImage = !moveImage;
			}
		}
		else
		{
			OffsetRect(&playerRect, dirX * speed, dirY * speed);

			if (playerRect.left < clientRect.left)
			{
				OffsetRect(&playerRect, clientRect.left - playerRect.left, 0);
				dirX = -dirX;
			}

			if (playerRect.right > clientRect.right)
			{
				OffsetRect(&playerRect, clientRect.right - playerRect.right, 0);
				dirX = -dirX;
			}

			if (playerRect.top < clientRect.top)
			{
				OffsetRect(&playerRect, 0, clientRect.top - playerRect.top);
				dirY = -dirY;
			}

			if (playerRect.bottom > clientRect.bottom)
			{
				OffsetRect(&playerRect, 0, clientRect.bottom - playerRect.bottom);
				dirY = -dirY;
			}

			moveImage = !moveImage;
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		int clientW = rt.right - rt.left;
		int clientH = rt.bottom - rt.top;

		HDC mDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, clientW, clientH);
		HBITMAP oldMemBitmap = (HBITMAP)SelectObject(mDC, memBitmap);

		FillRect(mDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));
		// 배경
		backGround.Draw(mDC, 0, 0, rt.right, rt.bottom,
			0, 0, backGround.GetWidth(), backGround.GetHeight());
		// 고라니
		int playerWidth = playerRect.right - playerRect.left;
		int playerHeight = playerRect.bottom - playerRect.top;
		SetStretchBltMode(mDC, COLORONCOLOR);

		if (rotateMode)
		{
			CImage* rotateImage = &rotateGorani1;

			if (rotateIndex == 1)
			{
				rotateImage = &rotateGorani2;
			}
			else if (rotateIndex == 2)
			{
				rotateImage = &rotateGorani3;
			}
			else if (rotateIndex == 3)
			{
				rotateImage = &rotateGorani4;
			}

			int rotateWidth = rotateImage->GetWidth();
			int rotateHeight = rotateImage->GetHeight();
			HDC goraniDC = rotateImage->GetDC();
			COLORREF goraniBackColor = GetPixel(goraniDC, 0, 0);
			TransparentBlt(mDC, playerRect.left, playerRect.top, playerWidth, playerHeight,
				goraniDC, 0, 0, rotateWidth, rotateHeight, goraniBackColor);
			rotateImage->ReleaseDC();
		}
		else if (!moveImage)
		{
			int gorani1Width = playerGorani1.GetWidth();
			int gorani1Height = playerGorani1.GetHeight();
			HDC goraniDC = playerGorani1.GetDC();
			COLORREF goraniBackColor = GetPixel(goraniDC, 0, 0);
			TransparentBlt(mDC, playerRect.left, playerRect.top, playerWidth, playerHeight,
				goraniDC, 0, 0, gorani1Width, gorani1Height, goraniBackColor);
			playerGorani1.ReleaseDC();
		}
		else if (moveImage)
		{

			int gorani2Width = playerGorani2.GetWidth();
			int gorani2Height = playerGorani2.GetHeight();
			HDC goraniDC = playerGorani2.GetDC();
			COLORREF goraniBackColor = GetPixel(goraniDC, 0, 0);
			TransparentBlt(mDC, playerRect.left, playerRect.top, playerWidth, playerHeight,
				goraniDC, 0, 0, gorani2Width, gorani2Height, goraniBackColor);
			playerGorani2.ReleaseDC();
		}

		// 승건이 그리기

		if (createChiwawa)
		{
			int chiwawaWidth = chiwawa1.GetWidth();
			int chiwawaHeight = chiwawa1.GetHeight();
			HDC chiwawaDC = chiwawa1.GetDC();
			COLORREF chiwawaBackColor = GetPixel(chiwawaDC, 0, 0);
			TransparentBlt(mDC, chiwawaRect.left, chiwawaRect.top, chiwawaWidth, chiwawaHeight,
				chiwawaDC, 0, 0, chiwawaWidth, chiwawaHeight, chiwawaBackColor);
			chiwawa1.ReleaseDC();
		}

		// 잔디
		if (createGrass)
		{
			int grassWidth = grassImage.GetWidth();
			int grassHeight = grassImage.GetHeight();

			HDC grassDC = grassImage.GetDC();
			COLORREF grassBackColor = GetPixel(grassDC, 0, 0);

			TransparentBlt(mDC, grassRect.left, grassRect.top, grassWidth, grassHeight,
				grassDC, 0, 0, grassWidth, grassHeight, grassBackColor);

			grassImage.ReleaseDC();
		}

		BitBlt(hDC, 0, 0, clientW, clientH, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldMemBitmap);
		DeleteObject(memBitmap);
		DeleteDC(mDC);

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


int WINAPI WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR lpszCmdParam,
	int nCmdShow
)
{
	HWND hWnd;
	MSG Message;
	WNDCLASSEX WndClass = {};

	WndClass.cbSize = sizeof(WndClass);
	WndClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	WndClass.lpfnWndProc = WndProc;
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
		800,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}

