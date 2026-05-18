#include <windows.h>
#include <atlimage.h>
#include <random>
#include <vector>

using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> rndX(40, 760);
uniform_int_distribution<int> rndY(40, 760);

const int preySize = 10;
const int preyCnt = 20;
const int obsCnt = 8;
const int obsSize = 40;
const int bulletSize = 10;
const int bulletSpeed = 10;

enum Direct
{
	Left,
	Right,
	Top,
	Bottom
};

struct Prey
{
	COLORREF preyColor;
	Direct dir;
	int centerX;
	int centerY;
	RECT rt;
};

struct Obstacle
{
	COLORREF obsColor;
	int centerX;
	int centerY;
	RECT rt;
};

struct Bullet
{
	COLORREF color;
	Direct dir;
	int centerX;
	int centerY;
	RECT rt;
};

struct PackMan
{
	COLORREF color;
	Direct dir;
	RECT rt;
};

void SetPreyRect(Prey& prey)
{
	prey.rt.left = prey.centerX - preySize;
	prey.rt.top = prey.centerY - preySize;
	prey.rt.right = prey.centerX + preySize;
	prey.rt.bottom = prey.centerY + preySize;
}

void SetObstacleRect(Obstacle& obs)
{
	obs.rt.left = obs.centerX - obsSize;
	obs.rt.top = obs.centerY - obsSize;
	obs.rt.right = obs.centerX + obsSize;
	obs.rt.bottom = obs.centerY + obsSize;
}

void SetBullet(Bullet& bul, const PackMan& packMan)
{
	bul.color = packMan.color;
	bul.dir = packMan.dir;

	if (packMan.dir == Left)
	{
		bul.centerX = packMan.rt.left - bulletSize;
		bul.centerY = (packMan.rt.top + packMan.rt.bottom) / 2;
	}
	else if (packMan.dir == Right)
	{
		bul.centerX = packMan.rt.right + bulletSize;
		bul.centerY = (packMan.rt.top + packMan.rt.bottom) / 2;
	}
	else if (packMan.dir == Top)
	{
		bul.centerX = (packMan.rt.left + packMan.rt.right) / 2;
		bul.centerY = packMan.rt.top - bulletSize;
	}
	else if (packMan.dir == Bottom)
	{
		bul.centerX = (packMan.rt.left + packMan.rt.right) / 2;
		bul.centerY = packMan.rt.bottom + bulletSize;
	}

	bul.rt.left = bul.centerX - bulletSize;
	bul.rt.right = bul.centerX + bulletSize;
	bul.rt.top = bul.centerY - bulletSize;
	bul.rt.bottom = bul.centerY + bulletSize;
}

bool IsInBackGround(const RECT& backGroundRect, const RECT& targetRt)
{
	return targetRt.left >= backGroundRect.left &&
		targetRt.right <= backGroundRect.right &&
		targetRt.top >= backGroundRect.top &&
		targetRt.bottom <= backGroundRect.bottom;
}

void MakeRandomDir(Prey& pr)
{
	uniform_int_distribution<int> uin(0, 3);

	pr.dir = (Direct)uin(gen);
}

COLORREF MakeRandomColor()
{
	uniform_int_distribution<int> rndC(0, 255);
	return RGB(rndC(gen), rndC(gen), rndC(gen));
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static CImage backGround;
	static RECT backGroundRect;
	static PackMan packMan;

	static Prey prey[preyCnt];
	static Obstacle obs[obsCnt];
	static vector<Bullet> bullet{};

	static int startX = 150;
	static int startY = 558;
	static int endX = 150;
	static int endY = 592;

	static int dx, dy;
	static int checkPrey{};
	static int checkBullet{};
	static int bulletDelay{};

	static bool movePack = false;
	static bool fireBullet = false;
	static bool createPrey[preyCnt]{ false };

	switch (msg)
	{
	case WM_CREATE:
	{
		backGround.Load(TEXT("image\\packman-backGround.png"));
		backGroundRect.left = 0;
		backGroundRect.top = 0;
		backGroundRect.right = backGround.GetWidth();
		backGroundRect.bottom = backGround.GetHeight();

		packMan.rt.left = 50;
		packMan.rt.top = 550;
		packMan.rt.right = 100;
		packMan.rt.bottom = 600;

		packMan.color = RGB(255, 255, 0);
		for (int i = 0; i < preyCnt; ++i) {
			prey[i].preyColor = MakeRandomColor();
		}

		for (int i = 0; i < obsCnt; ++i)
		{
			bool flag = true;
			while (flag)
			{
				int posX = rndX(gen);
				int posY = rndY(gen);
				bool overlap = false;
				RECT compareRt{};
				RECT candidateRt{};

				candidateRt.left = posX - obsSize;
				candidateRt.top = posY - obsSize;
				candidateRt.right = posX + obsSize;
				candidateRt.bottom = posY + obsSize;

				if (IntersectRect(&compareRt, &packMan.rt, &candidateRt))
				{
					overlap = true;
				}

				for (int j = 0; j < i; ++j)
				{
					if (IntersectRect(&compareRt, &candidateRt, &obs[j].rt))
					{
						overlap = true;
						break;
					}
				}
				if (!overlap)
				{
					obs[i].centerX = posX;
					obs[i].centerY = posY;
					SetObstacleRect(obs[i]);
					flag = false;
				}
			}
			obs[i].obsColor = RGB(0, 100, 255);
		}

		packMan.dir = Right;
		dx = 5;
		dy = 5;

		SetTimer(hWnd, 1, 16, NULL);
		SetTimer(hWnd, 2, 120, NULL);

		break;
	}
	case WM_CHAR:
	{
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_LEFT:
			packMan.dir = Left;
			break;
		case VK_RIGHT:
			packMan.dir = Right;
			break;
		case VK_UP:
			packMan.dir = Top;
			break;
		case VK_DOWN:
			packMan.dir = Bottom;
			break;
		case VK_RETURN:
		{
			if (!fireBullet)
			{
				Bullet newBullet;
				SetBullet(newBullet, packMan);
				bullet.push_back(newBullet);
				bulletDelay = 0;
			}
			fireBullet = true;
			break;
		}
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYUP:
	{
		if (wParam == VK_RETURN)
		{
			fireBullet = false;
			bulletDelay = 0;
		}
		break;
	}
	case WM_TIMER:
	{
		if (wParam == 1)
		{
			RECT nextRect = packMan.rt;
			RECT compareRt{};

			if (fireBullet)
			{
				++bulletDelay;
				if (bulletDelay >= 4)
				{
					Bullet newBullet;
					SetBullet(newBullet, packMan);
					bullet.push_back(newBullet);
					bulletDelay = 0;
				}
			}

			// 먹이 생성
			if (!createPrey[checkPrey])
			{
				bool flag = true;
				while (flag)
				{
					int posX = rndX(gen);
					int posY = rndY(gen);
					bool overlap = false;
					RECT candidateRt{};

					candidateRt.left = posX - preySize;
					candidateRt.top = posY - preySize;
					candidateRt.right = posX + preySize;
					candidateRt.bottom = posY + preySize;

					if (IntersectRect(&compareRt, &packMan.rt, &candidateRt))
					{
						overlap = true;
					}

					for (int i = 0; i < obsCnt; ++i)
					{
						if (IntersectRect(&compareRt, &candidateRt, &obs[i].rt))
						{
							overlap = true;
							break;
						}
					}

					for (int i = 0; i < preyCnt; ++i)
					{
						if (createPrey[i] && IntersectRect(&compareRt, &candidateRt, &prey[i].rt))
						{
							overlap = true;
							break;
						}
					}

					if (!overlap)
					{
						prey[checkPrey].centerX = posX;
						prey[checkPrey].centerY = posY;
						prey[checkPrey].preyColor = MakeRandomColor();
						SetPreyRect(prey[checkPrey]);
						MakeRandomDir(prey[checkPrey]);
						flag = false;
					}
				}

				createPrey[checkPrey] = true;
			}

			RECT nextPrey = prey[checkPrey].rt;

			// 애니메이션
			if (packMan.dir == Left)
			{
				OffsetRect(&nextRect, -dx, 0);
			}
			else if (packMan.dir == Right)
			{
				OffsetRect(&nextRect, dx, 0);
			}
			else if (packMan.dir == Top)
			{
				OffsetRect(&nextRect, 0, -dy);
			}
			else if (packMan.dir == Bottom)
			{
				OffsetRect(&nextRect, 0, dy);
			}

			if (prey[checkPrey].dir == Left)
			{
				OffsetRect(&nextPrey, -dx, 0);
			}
			else if (prey[checkPrey].dir == Right)
			{
				OffsetRect(&nextPrey, dx, 0);
			}
			else if (prey[checkPrey].dir == Top)
			{
				OffsetRect(&nextPrey, 0, -dy);
			}
			else if (prey[checkPrey].dir == Bottom)
			{
				OffsetRect(&nextPrey, 0, dy);
			}

			if (IsInBackGround(backGroundRect, nextRect))
			{
				packMan.rt = nextRect;
			}
			else
			{
				if (packMan.dir == Left)
				{
					packMan.dir = Right;
				}
				else if (packMan.dir == Right)
				{
					packMan.dir = Left;
				}
				else if (packMan.dir == Top)
				{
					packMan.dir = Bottom;
				}
				else if (packMan.dir == Bottom)
				{
					packMan.dir = Top;
				}
			}

			bool hitPreyObstacle = false;

			if (!IsInBackGround(backGroundRect, nextPrey))
			{
				hitPreyObstacle = true;

				if (prey[checkPrey].dir == Left)
				{
					prey[checkPrey].dir = Right;
				}
				else if (prey[checkPrey].dir == Right)
				{
					prey[checkPrey].dir = Left;
				}
				else if (prey[checkPrey].dir == Top)
				{
					prey[checkPrey].dir = Bottom;
				}
				else if (prey[checkPrey].dir == Bottom)
				{
					prey[checkPrey].dir = Top;
				}
			}

			for (int i = (int)bullet.size() - 1; i >= 0; --i)
			{
				if (bullet[i].dir == Left)
				{
					OffsetRect(&bullet[i].rt, -bulletSpeed, 0);
				}
				else if (bullet[i].dir == Right)
				{
					OffsetRect(&bullet[i].rt, bulletSpeed, 0);
				}
				else if (bullet[i].dir == Top)
				{
					OffsetRect(&bullet[i].rt, 0, -bulletSpeed);
				}
				else if (bullet[i].dir == Bottom)
				{
					OffsetRect(&bullet[i].rt, 0, bulletSpeed);
				}

				if (!IsInBackGround(backGroundRect, bullet[i].rt))
				{
					bullet.erase(bullet.begin() + i);
				}
			}

			// 총알과 장애물 충돌
			for (int j = 0; j < obsCnt; ++j) {
				for (int i = 0; i < bullet.size(); ++i) {
					if (IntersectRect(&compareRt, &obs[j].rt, &bullet[i].rt))
				}
			}


			// 장애물과 먹이 충돌
			for (int i = 0; i < obsCnt; ++i) {
				if (IntersectRect(&compareRt, &nextPrey, &obs[i].rt))
				{
					hitPreyObstacle = true;
					if (prey[checkPrey].dir == Left)
					{
						prey[checkPrey].dir = Right;
					}
					else if (prey[checkPrey].dir == Right)
					{
						prey[checkPrey].dir = Left;
					}
					else if (prey[checkPrey].dir == Top)
					{
						prey[checkPrey].dir = Bottom;
					}
					else if (prey[checkPrey].dir == Bottom)
					{
						prey[checkPrey].dir = Top;
					}
				}

				// 주인공과 장애물 충돌
				if (IntersectRect(&compareRt, &packMan.rt, &obs[i].rt))
				{
					if (packMan.dir == Left)
					{
						packMan.dir = Right;
					}
					else if (packMan.dir == Right)
					{
						packMan.dir = Left;
					}
					else if (packMan.dir == Top)
					{
						packMan.dir = Bottom;
					}
					else if (packMan.dir == Bottom)
					{
						packMan.dir = Top;
					}
				}
			}

			// 주인공과 먹이 충돌
			if (!hitPreyObstacle)
			{
				prey[checkPrey].rt = nextPrey;
			}

			if (IntersectRect(&compareRt, &packMan.rt, &prey[checkPrey].rt))
			{
				createPrey[checkPrey] = false;
				packMan.color = prey[checkPrey].preyColor;
				InflateRect(&packMan.rt, dx, dy);
				++checkPrey;
			}

			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		if (wParam == 2)
		{
			movePack = !movePack;
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);
		RECT rt;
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

		// 파이
		HBRUSH packBrush, oldPBrush;
		packBrush = CreateSolidBrush(packMan.color);
		oldPBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)packBrush);

		int centerX = (packMan.rt.left + packMan.rt.right) / 2;
		int centerY = (packMan.rt.top + packMan.rt.bottom) / 2;
		int mouthSize;
		if (!movePack)
		{
			mouthSize = 25;
		}
		else if (movePack)
		{
			mouthSize = 10;
		}
		int startX = 0;
		int startY = 0;
		int endX = 0;
		int endY = 0;

		if (packMan.dir == Right)
		{
			startX = packMan.rt.right;
			startY = centerY - mouthSize;

			endX = packMan.rt.right;
			endY = centerY + mouthSize;
		}
		else if (packMan.dir == Left)
		{
			startX = packMan.rt.left;
			startY = centerY + mouthSize;

			endX = packMan.rt.left;
			endY = centerY - mouthSize;
		}
		else if (packMan.dir == Top)
		{
			startX = centerX - mouthSize;
			startY = packMan.rt.top;

			endX = centerX + mouthSize;
			endY = packMan.rt.top;
		}
		else if (packMan.dir == Bottom)
		{
			startX = centerX + mouthSize;
			startY = packMan.rt.bottom;

			endX = centerX - mouthSize;
			endY = packMan.rt.bottom;
		}


		Pie(mDC, packMan.rt.left, packMan.rt.top, packMan.rt.right, packMan.rt.bottom,
			startX, startY, endX, endY);

		// 총알 만들기


		for (int i = 0; i < bullet.size(); ++i) {
			int left = bullet[i].rt.left;
			int right = bullet[i].rt.right;
			int top = bullet[i].rt.top;
			int bottom = bullet[i].rt.bottom;

			Ellipse(mDC, left, top, right, bottom);

		}


		SelectObject(mDC, oldPBrush);
		DeleteObject(packBrush);

		// 장애물
		for (int i = 0; i < obsCnt; ++i) {
			HBRUSH obsBrush, oldOBrush;
			obsBrush = CreateSolidBrush(obs[i].obsColor);
			oldOBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)obsBrush);

			Rectangle(mDC, obs[i].rt.left, obs[i].rt.top, obs[i].rt.right, obs[i].rt.bottom);

			SelectObject(mDC, oldOBrush);
			DeleteObject(obsBrush);
		}

		// 먹이

		for (int i = 0; i < preyCnt; ++i) {
			if (createPrey[i])
			{
				HBRUSH preyBrush, oldPreBrush;
				preyBrush = CreateSolidBrush(prey[i].preyColor);
				oldPreBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)preyBrush);

				Ellipse(mDC, prey[i].rt.left, prey[i].rt.top, prey[i].rt.right, prey[i].rt.bottom);

				SelectObject(mDC, oldPreBrush);
				DeleteObject(preyBrush);
			}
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

	const wchar_t* lpszClass = L"Window Class";
	const wchar_t* lpszWindowName = L"WinAPI Basic";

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

