#include <windows.h>
#include <atlimage.h>
#include <vector>
#include <random>

using namespace std;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"WindowProgramming57";
LPCTSTR lpszWindowName = L"Practice 5-7";

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

struct Monster
{
	RECT rt;
	bool packman;
	bool air;
	int speed;
	int frame;
};

struct Boom
{
	int x;
	int y;
	int frame;
};

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static CImage backGround;
	static CImage ground;
	static CImage gorani1;
	static CImage gorani2;
	static CImage chiwawa;
	static CImage packman1;
	static CImage packman2;

	static RECT playerRect{};
	static bool createPlayer = false;
	static bool leftKey = false;
	static bool rightKey = false;
	static bool upKey = false;
	static bool downKey = false;
	static bool jump = false;
	static bool sit = false;

	static int jumpFrame = 0;
	static int backX = 0;
	static int groundX = 0;
	static int aniFrame = 0;

	static vector<Monster> monsters;
	static vector<Boom> booms;

	static random_device rd;
	static mt19937 gen(rd());

	const int timerMove = 1;
	const int timerAni = 2;
	const int playerW = 100;
	const int playerH = 88;
	const int monsterW = 62;
	const int monsterH = 53;
	const int jumpMaxFrame = 24;

	switch (msg)
	{
	case WM_CREATE:
	{
		backGround.Load(TEXT("image\\5-7backGround.png"));
		ground.Load(TEXT("image\\5-7ground.png"));
		gorani1.Load(TEXT("image\\MoveGorani1.png"));
		gorani2.Load(TEXT("image\\MoveGorani2.png"));
		chiwawa.Load(TEXT("image\\chiwawa1.png"));
		packman1.Load(TEXT("image\\packman1.png"));
		packman2.Load(TEXT("image\\packman2.png"));

		SetTimer(hWnd, timerMove, 16, NULL);
		SetTimer(hWnd, timerAni, 80, NULL);
		break;
	}
	case WM_RBUTTONDOWN:
	{
		RECT client{};
		GetClientRect(hWnd, &client);

		int mx = LOWORD(lParam);
		int groundTop = client.bottom * 68 / 100;

		if (mx < playerW / 2) mx = playerW / 2;
		if (mx > client.right - playerW / 2) mx = client.right - playerW / 2;

		playerRect.left = mx - playerW / 2;
		playerRect.right = playerRect.left + playerW;
		playerRect.bottom = groundTop + 8;
		playerRect.top = playerRect.bottom - playerH;

		createPlayer = true;
		jump = false;
		sit = false;
		jumpFrame = 0;
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_LBUTTONDOWN:
	{
		RECT client{};
		GetClientRect(hWnd, &client);

		uniform_int_distribution<int> typeRnd(0, 1);
		uniform_int_distribution<int> laneRnd(0, 1);
		uniform_int_distribution<int> speedRnd(3, 7);
		uniform_int_distribution<int> gapRnd(20, 250);

		Monster monster{};
		monster.packman = typeRnd(gen) == 1;
		monster.air = laneRnd(gen) == 1;
		monster.speed = speedRnd(gen);
		monster.frame = 0;

		int groundTop = client.bottom * 68 / 100;
		int left = -monsterW - gapRnd(gen);
		int top;

		if (monster.air)
		{
			uniform_int_distribution<int> yRnd(100, groundTop - 170);
			top = yRnd(gen);
		}
		else
		{
			top = groundTop + 8 - monsterH;
		}

		monster.rt = { left, top, left + monsterW, top + monsterH };
		monsters.push_back(monster);

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYDOWN:
	{
		if (wParam == VK_LEFT) leftKey = true;
		if (wParam == VK_RIGHT) rightKey = true;
		if (wParam == VK_UP) upKey = true;
		if (wParam == VK_DOWN) downKey = true;

		if ((wParam == 'J' || wParam == 'j') && createPlayer && !jump)
		{
			jump = true;
			sit = false;
			jumpFrame = 0;
		}
		if (wParam == 'K' || wParam == 'k')
		{
			sit = true;
		}
		if (wParam == 'R' || wParam == 'r')
		{
			createPlayer = false;
			leftKey = rightKey = upKey = downKey = false;
			jump = false;
			sit = false;
			jumpFrame = 0;
			backX = 0;
			groundX = 0;
			monsters.clear();
			booms.clear();
		}
		if (wParam == 'Q' || wParam == 'q')
		{
			DestroyWindow(hWnd);
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYUP:
	{
		if (wParam == VK_LEFT) leftKey = false;
		if (wParam == VK_RIGHT) rightKey = false;
		if (wParam == VK_UP) upKey = false;
		if (wParam == VK_DOWN) downKey = false;
		if (wParam == 'K' || wParam == 'k') sit = false;
		break;
	}
	case WM_TIMER:
	{
		RECT client{};
		GetClientRect(hWnd, &client);
		int clientW = client.right - client.left;
		int groundTop = client.bottom * 68 / 100;

		if (wParam == timerAni)
		{
			++aniFrame;
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}

		if (clientW <= 0)
		{
			break;
		}

		backX = (backX + 4) % clientW;
		groundX = (groundX + 1) % clientW;

		if (createPlayer)
		{
			int dx = 0;
			int dy = 0;

			if (leftKey) dx -= 7;
			if (rightKey) dx += 7;
			if (upKey) dy -= 7;
			if (downKey) dy += 7;

			OffsetRect(&playerRect, dx, dy);

			if (playerRect.left < 0) OffsetRect(&playerRect, -playerRect.left, 0);
			if (playerRect.right > client.right) OffsetRect(&playerRect, client.right - playerRect.right, 0);
			if (playerRect.top < 25) OffsetRect(&playerRect, 0, 25 - playerRect.top);
			if (playerRect.bottom > groundTop + 8) OffsetRect(&playerRect, 0, groundTop + 8 - playerRect.bottom);

			if (jump)
			{
				++jumpFrame;
				if (jumpFrame >= jumpMaxFrame)
				{
					jump = false;
					jumpFrame = 0;
				}
			}
		}

		for (int i = 0; i < (int)monsters.size(); ++i)
		{
			OffsetRect(&monsters[i].rt, monsters[i].speed, 0);
			++monsters[i].frame;

			if (monsters[i].rt.left > client.right)
			{
				uniform_int_distribution<int> typeRnd(0, 1);
				uniform_int_distribution<int> laneRnd(0, 1);
				uniform_int_distribution<int> speedRnd(3, 7);
				uniform_int_distribution<int> gapRnd(20, 250);

				monsters[i].packman = typeRnd(gen) == 1;
				monsters[i].air = laneRnd(gen) == 1;
				monsters[i].speed = speedRnd(gen);

				int left = -monsterW - gapRnd(gen);
				int top;

				if (monsters[i].air)
				{
					uniform_int_distribution<int> yRnd(100, groundTop - 170);
					top = yRnd(gen);
				}
				else
				{
					top = groundTop + 8 - monsterH;
				}

				monsters[i].rt = { left, top, left + monsterW, top + monsterH };
			}
		}

		if (createPlayer)
		{
			RECT drawPlayer = playerRect;
			if (jump)
			{
				int lift;
				if (jumpFrame <= jumpMaxFrame / 2)
				{
					lift = jumpFrame * 8;
				}
				else
				{
					lift = (jumpMaxFrame - jumpFrame) * 8;
				}
				OffsetRect(&drawPlayer, 0, -lift);
			}
			if (sit && !jump)
			{
				drawPlayer.top += (drawPlayer.bottom - drawPlayer.top) / 3;
			}

			for (int i = 0; i < (int)monsters.size(); ++i)
			{
				RECT cross{};
				if (IntersectRect(&cross, &drawPlayer, &monsters[i].rt))
				{
					booms.push_back({ (cross.left + cross.right) / 2, (cross.top + cross.bottom) / 2, 0 });

					uniform_int_distribution<int> typeRnd(0, 1);
					uniform_int_distribution<int> laneRnd(0, 1);
					uniform_int_distribution<int> speedRnd(3, 7);
					uniform_int_distribution<int> gapRnd(60, 280);

					monsters[i].packman = typeRnd(gen) == 1;
					monsters[i].air = laneRnd(gen) == 1;
					monsters[i].speed = speedRnd(gen);

					int left = -monsterW - gapRnd(gen);
					int top;

					if (monsters[i].air)
					{
						uniform_int_distribution<int> yRnd(100, groundTop - 170);
						top = yRnd(gen);
					}
					else
					{
						top = groundTop + 8 - monsterH;
					}

					monsters[i].rt = { left, top, left + monsterW, top + monsterH };
				}
			}
		}

		for (int i = (int)booms.size() - 1; i >= 0; --i)
		{
			++booms[i].frame;
			if (booms[i].frame > 16)
			{
				booms.erase(booms.begin() + i);
			}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT client{};
		GetClientRect(hWnd, &client);
		int clientW = client.right - client.left;
		int clientH = client.bottom - client.top;

		HDC mDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, clientW, clientH);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(mDC, memBitmap);

		FillRect(mDC, &client, (HBRUSH)GetStockObject(WHITE_BRUSH));

		if (!backGround.IsNull() && clientW > 0)
		{
			backGround.Draw(mDC, -backX, 0, clientW, clientH, 0, 0, backGround.GetWidth(), backGround.GetHeight());
			backGround.Draw(mDC, clientW - backX, 0, clientW, clientH, 0, 0, backGround.GetWidth(), backGround.GetHeight());
		}

		if (!ground.IsNull() && clientW > 0)
		{
			ground.TransparentBlt(mDC, -groundX, 0, clientW, clientH,
				0, 0, ground.GetWidth(), ground.GetHeight(), RGB(255, 255, 255));
			ground.TransparentBlt(mDC, clientW - groundX, 0, clientW, clientH,
				0, 0, ground.GetWidth(), ground.GetHeight(), RGB(255, 255, 255));
		}	

		for (int i = 0; i < (int)monsters.size(); ++i)
		{
			RECT drawMonster = monsters[i].rt;
			if ((monsters[i].frame / 8) % 2 == 1)
			{
				OffsetRect(&drawMonster, 0, -5);
			}

			if (monsters[i].packman)
			{
				CImage& packman = ((monsters[i].frame / 8) % 2 == 0) ? packman1 : packman2;
				if (!packman.IsNull())
				{
					packman.Draw(mDC, drawMonster.left, drawMonster.top,
						drawMonster.right - drawMonster.left, drawMonster.bottom - drawMonster.top,
						0, 0, packman.GetWidth(), packman.GetHeight());
				}
			}
			else
			{
				if (!chiwawa.IsNull())
				{
					chiwawa.Draw(mDC, drawMonster.left, drawMonster.top,
						drawMonster.right - drawMonster.left, drawMonster.bottom - drawMonster.top,
						0, 0, chiwawa.GetWidth(), chiwawa.GetHeight());
				}
			}
		}

		if (createPlayer)
		{
			RECT drawPlayer = playerRect;
			if (jump)
			{
				int lift;
				if (jumpFrame <= jumpMaxFrame / 2)
				{
					lift = jumpFrame * 8;
				}
				else
				{
					lift = (jumpMaxFrame - jumpFrame) * 8;
				}
				OffsetRect(&drawPlayer, 0, -lift);
			}
			if (sit && !jump)
			{
				drawPlayer.top += (drawPlayer.bottom - drawPlayer.top) / 3;
			}

			CImage& gorani = ((aniFrame / 2) % 2 == 0) ? gorani1 : gorani2;
			if (!gorani.IsNull())
			{
				gorani.Draw(mDC, drawPlayer.left, drawPlayer.top,
					drawPlayer.right - drawPlayer.left, drawPlayer.bottom - drawPlayer.top,
					0, 0, gorani.GetWidth(), gorani.GetHeight());
			}
		}

		for (int i = 0; i < (int)booms.size(); ++i)
		{
			int r = 8 + booms[i].frame * 2;
			HBRUSH brush = CreateSolidBrush(RGB(255, 80, 0));
			HBRUSH oldBrush = (HBRUSH)SelectObject(mDC, brush);

			Ellipse(mDC, booms[i].x - r, booms[i].y - r, booms[i].x + r, booms[i].y + r);

			SelectObject(mDC, oldBrush);
			DeleteObject(brush);
		}

		BitBlt(hDC, 0, 0, clientW, clientH, mDC, 0, 0, SRCCOPY);

		SelectObject(mDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(mDC);

		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY:
	{
		KillTimer(hWnd, timerMove);
		KillTimer(hWnd, timerAni);
		PostQuitMessage(0);
		break;
	}
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}

	return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
	HWND hWnd;
	MSG Message;

	g_hInst = hInstance;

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
		980,
		590,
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
