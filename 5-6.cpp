#include <windows.h>
#include <atlimage.h>
#include <random>
#include <vector>

using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> rndX(40, 760);
uniform_int_distribution<int> rndY(40, 760);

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
	bool create;
	RECT rt;
};

struct Obstacle
{
	COLORREF obsColor;
	int centerX;
	int centerY;
	int obsSize;
	bool create;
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

const int preySize = 10;
const int preyCnt = 30;
const int obsCnt = 4;

const int bulletSize = 10;
const int bulletSpeed = 10;
const int twinMax = 3;
const int twinGap = 55;
const int jumpDistance = 100;
const int followFrameGap = 12;
const int jumpFrameMax = 12;

vector<Prey> prey;
Obstacle obs[obsCnt];
vector<Bullet> bullet{};
vector<PackMan> packMan;
vector<PackMan> packManTrace;

bool jumpPackMan = false;
int jumpFrame = 0;
Direct jumpDir = Right;

void SetPreyRect(Prey& prey)
{
	prey.rt.left = prey.centerX - preySize;
	prey.rt.top = prey.centerY - preySize;
	prey.rt.right = prey.centerX + preySize;
	prey.rt.bottom = prey.centerY + preySize;
}

void SetObstacleRect(Obstacle& obs)
{
	obs.rt.left = obs.centerX - obs.obsSize;
	obs.rt.top = obs.centerY - obs.obsSize;
	obs.rt.right = obs.centerX + obs.obsSize;
	obs.rt.bottom = obs.centerY + obs.obsSize;
}

void SetBullet(Bullet& bul, const PackMan& target)
{
	bul.color = target.color;
	bul.dir = target.dir;

	if (target.dir == Left)
	{
		bul.centerX = target.rt.left - bulletSize;
		bul.centerY = (target.rt.top + target.rt.bottom) / 2;
	}
	else if (target.dir == Right)
	{
		bul.centerX = target.rt.right + bulletSize;
		bul.centerY = (target.rt.top + target.rt.bottom) / 2;
	}
	else if (target.dir == Top)
	{
		bul.centerX = (target.rt.left + target.rt.right) / 2;
		bul.centerY = target.rt.top - bulletSize;
	}
	else if (target.dir == Bottom)
	{
		bul.centerX = (target.rt.left + target.rt.right) / 2;
		bul.centerY = target.rt.bottom + bulletSize;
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

void MakeRandomSize(Obstacle& obs)
{
	uniform_int_distribution<int> rndS(10, 40);
	obs.obsSize = rndS(gen);
}

void ReverseDir(Direct& dir)
{
	if (dir == Left)
	{
		dir = Right;
	}
	else if (dir == Right)
	{
		dir = Left;
	}
	else if (dir == Top)
	{
		dir = Bottom;
	}
	else if (dir == Bottom)
	{
		dir = Top;
	}
}

void OffsetByDir(RECT& rt, Direct dir, int dx, int dy)
{
	if (dir == Left)
	{
		OffsetRect(&rt, -dx, 0);
	}
	else if (dir == Right)
	{
		OffsetRect(&rt, dx, 0);
	}
	else if (dir == Top)
	{
		OffsetRect(&rt, 0, -dy);
	}
	else if (dir == Bottom)
	{
		OffsetRect(&rt, 0, dy);
	}
}

int GetCenterX(const RECT& rt)
{
	return (rt.left + rt.right) / 2;
}

int GetCenterY(const RECT& rt)
{
	return (rt.top + rt.bottom) / 2;
}

int Abs(int value)
{
	return value < 0 ? -value : value;
}

bool AddPackMan()
{
	if (packMan.empty() || (int)packMan.size() >= twinMax + 1)
	{
		return false;
	}

	PackMan newPackMan = packMan.back();
	int traceIndex = (int)packMan.size() * followFrameGap;
	if (traceIndex < (int)packManTrace.size())
	{
		newPackMan = packManTrace[traceIndex];
	}
	else
	{
		OffsetByDir(newPackMan.rt, newPackMan.dir, -twinGap, -twinGap);
	}

	packMan.push_back(newPackMan);
	return true;
}

void SavePackManTrace()
{
	if (packMan.empty())
	{
		return;
	}

	packManTrace.insert(packManTrace.begin(), packMan[0]);

	int maxTrace = followFrameGap * twinMax + 1;
	if ((int)packManTrace.size() > maxTrace)
	{
		packManTrace.pop_back();
	}
}

void MoveTwinPackMan()
{
	for (int i = 1; i < (int)packMan.size(); ++i)
	{
		int traceIndex = i * followFrameGap;
		if (traceIndex < (int)packManTrace.size())
		{
			packMan[i] = packManTrace[traceIndex];
		}
	}
}

bool CanMovePackMan(const RECT& backGroundRect, const RECT& nextRect)
{
	RECT compareRt{};

	if (!IsInBackGround(backGroundRect, nextRect))
	{
		return false;
	}

	for (int i = 0; i < obsCnt; ++i)
	{
		if (obs[i].create && IntersectRect(&compareRt, &nextRect, &obs[i].rt))
		{
			return false;
		}
	}

	return true;
}

void StartJumpPackMan()
{
	if (packMan.empty() || jumpPackMan)
	{
		return;
	}

	jumpPackMan = true;
	jumpFrame = 0;
	jumpDir = packMan[0].dir;
}

void UpdateJumpPackMan(const RECT& backGroundRect)
{
	if (!jumpPackMan || packMan.empty())
	{
		return;
	}

	RECT nextRect = packMan[0].rt;
	int jumpStep = jumpDistance / jumpFrameMax;
	OffsetByDir(nextRect, jumpDir, jumpStep, jumpStep);

	if (CanMovePackMan(backGroundRect, nextRect))
	{
		packMan[0].rt = nextRect;
		++jumpFrame;
	}
	else
	{
		jumpPackMan = false;
	}

	if (jumpFrame >= jumpFrameMax)
	{
		jumpPackMan = false;
	}
}

int GetJumpLift()
{
	if (!jumpPackMan)
	{
		return 0;
	}

	int halfFrame = jumpFrameMax / 2;
	int distanceFromTop = Abs(jumpFrame - halfFrame);
	return 24 - distanceFromTop * 24 / halfFrame;
}

void DrawPackMan(HDC hDC, const PackMan& target, bool movePack)
{
	HBRUSH packBrush, oldPBrush;
	packBrush = CreateSolidBrush(target.color);
	oldPBrush = (HBRUSH)SelectObject(hDC, (HBRUSH)packBrush);

	int centerX = (target.rt.left + target.rt.right) / 2;
	int centerY = (target.rt.top + target.rt.bottom) / 2;
	int mouthSize;

	if (!movePack)
	{
		mouthSize = 25;
	}
	else
	{
		mouthSize = 10;
	}

	int startX = 0;
	int startY = 0;
	int endX = 0;
	int endY = 0;

	if (target.dir == Right)
	{
		startX = target.rt.right;
		startY = centerY - mouthSize;

		endX = target.rt.right;
		endY = centerY + mouthSize;
	}
	else if (target.dir == Left)
	{
		startX = target.rt.left;
		startY = centerY + mouthSize;

		endX = target.rt.left;
		endY = centerY - mouthSize;
	}
	else if (target.dir == Top)
	{
		startX = centerX - mouthSize;
		startY = target.rt.top;

		endX = centerX + mouthSize;
		endY = target.rt.top;
	}
	else if (target.dir == Bottom)
	{
		startX = centerX + mouthSize;
		startY = target.rt.bottom;

		endX = centerX - mouthSize;
		endY = target.rt.bottom;
	}

	Pie(hDC, target.rt.left, target.rt.top, target.rt.right, target.rt.bottom,
		startX, startY, endX, endY);

	SelectObject(hDC, oldPBrush);
	DeleteObject(packBrush);
}

bool AddPrey()
{
	if (prey.size() >= preyCnt)
	{
		return false;
	}

	Prey newPrey{};
	bool flag = true;
	int tryCount = 0;

	while (flag && tryCount < 1000)
	{
		++tryCount;

		int posX = rndX(gen);
		int posY = rndY(gen);
		bool overlap = false;
		RECT candidateRt{};
		RECT compareRt{};

		candidateRt.left = posX - preySize;
		candidateRt.top = posY - preySize;
		candidateRt.right = posX + preySize;
		candidateRt.bottom = posY + preySize;

		if (IntersectRect(&compareRt, &packMan[0].rt, &candidateRt))
		{
			overlap = true;
		}

		for (int i = 0; i < obsCnt; ++i)
		{
			if (obs[i].create && IntersectRect(&compareRt, &candidateRt, &obs[i].rt))
			{
				overlap = true;
				break;
			}
		}

		for (int i = 0; i < (int)prey.size(); ++i)
		{
			if (prey[i].create && IntersectRect(&compareRt, &candidateRt, &prey[i].rt))
			{
				overlap = true;
				break;
			}
		}

		if (!overlap)
		{
			newPrey.centerX = posX;
			newPrey.centerY = posY;
			newPrey.preyColor = MakeRandomColor();
			newPrey.create = true;
			SetPreyRect(newPrey);
			MakeRandomDir(newPrey);

			prey.push_back(newPrey);
			return true;
		}
	}

	return false;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static CImage backGround;
	static RECT backGroundRect;
	static int startX = 150;
	static int startY = 558;
	static int endX = 150;
	static int endY = 592;

	static int dx, dy;
	static int checkBullet{};
	static int bulletDelay{};
	static int checkObs[obsCnt]{};


	static bool movePack = false;
	static bool fireBullet = false;
	static bool createPrey = false;

	switch (msg)
	{
	case WM_CREATE:
	{
		backGround.Load(TEXT("image\\packman-backGround.png"));
		backGroundRect.left = 0;
		backGroundRect.top = 0;
		backGroundRect.right = backGround.GetWidth();
		backGroundRect.bottom = backGround.GetHeight();

		PackMan mainPackMan{};
		mainPackMan.rt.left = 50;
		mainPackMan.rt.top = 550;
		mainPackMan.rt.right = 100;
		mainPackMan.rt.bottom = 600;
		mainPackMan.color = RGB(255, 255, 0);
		mainPackMan.dir = Right;

		packMan.clear();
		packMan.push_back(mainPackMan);
		packManTrace.clear();
		SavePackManTrace();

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

				MakeRandomSize(obs[i]);

				candidateRt.left = posX - obs[i].obsSize;
				candidateRt.top = posY - obs[i].obsSize;
				candidateRt.right = posX + obs[i].obsSize;
				candidateRt.bottom = posY + obs[i].obsSize;

				if (IntersectRect(&compareRt, &packMan[0].rt, &candidateRt))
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
			obs[i].create = true;
		}

		AddPrey();

		dx = 5;
		dy = 5;

		SetTimer(hWnd, 1, 16, NULL);
		SetTimer(hWnd, 2, 120, NULL);

		break;
	}
	case WM_CHAR:
	{
		switch (wParam)
		{
		case 'a':
		{
			prey.clear();
			AddPrey();
			break;
		}
		case 't':
		{
			if ((int)packMan.size() < twinMax + 1)
			{
				AddPackMan();
				break;
			}
			else
			{
				packMan.pop_back();
				break;
			}
		}
		case 'j':
		{
			StartJumpPackMan();
			break;
		}
		break;
		}
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}
	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_LEFT:
			packMan[0].dir = Left;
			break;
		case VK_RIGHT:
			packMan[0].dir = Right;
			break;
		case VK_UP:
			packMan[0].dir = Top;
			break;
		case VK_DOWN:
			packMan[0].dir = Bottom;
			break;
		case VK_RETURN:
		{
			if (!fireBullet)
			{
				Bullet newBullet;
				SetBullet(newBullet, packMan[0]);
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
			RECT nextRect = packMan[0].rt;
			RECT compareRt{};

			if (fireBullet)
			{
				++bulletDelay;
				if (bulletDelay >= 4)
				{
					Bullet newBullet;
					SetBullet(newBullet, packMan[0]);
					bullet.push_back(newBullet);
					bulletDelay = 0;
				}
			}

			if (jumpPackMan)
			{
				UpdateJumpPackMan(backGroundRect);
			}
			else
			{
				OffsetByDir(nextRect, packMan[0].dir, dx, dy);

				if (CanMovePackMan(backGroundRect, nextRect))
				{
					packMan[0].rt = nextRect;
				}
				else
				{
					ReverseDir(packMan[0].dir);
				}
			}
			for (int i = (int)bullet.size() - 1; i >= 0; --i)
			{
				OffsetByDir(bullet[i].rt, bullet[i].dir, bulletSpeed, bulletSpeed);

				if (!IsInBackGround(backGroundRect, bullet[i].rt))
				{
					bullet.erase(bullet.begin() + i);
				}
			}

			for (int j = 0; j < obsCnt; ++j) {
				for (int i = (int)bullet.size() - 1; i >= 0; --i) {
					if (obs[j].create && IntersectRect(&compareRt, &obs[j].rt, &bullet[i].rt))
					{
						if (obs[j].obsSize < 10)
						{
							obs[j].create = false;
							bullet.erase(bullet.begin() + i);
						}
						else if (obs[j].obsSize > 10 && obs[j].obsSize < 20)
						{
							checkObs[]
						}
					}
				}
			}

			for (int i = (int)bullet.size() - 1; i >= 0; --i) {
				for (int j = (int)prey.size() - 1; j >= 0; --j)
				{
					if (prey[j].create && IntersectRect(&compareRt, &bullet[i].rt, &prey[j].rt))
					{
						AddPrey();
						bullet.erase(bullet.begin() + i);
						break;
					}
				}
			}

			for (int i = (int)prey.size() - 1; i >= 0; --i)
			{
				RECT nextPrey = prey[i].rt;
				bool hitPreyObstacle = false;
				OffsetByDir(nextPrey, prey[i].dir, dx, dy);

				if (!IsInBackGround(backGroundRect, nextPrey))
				{
					hitPreyObstacle = true;
					ReverseDir(prey[i].dir);
				}

				for (int j = 0; j < obsCnt; ++j)
				{
					if (obs[j].create && IntersectRect(&compareRt, &nextPrey, &obs[j].rt))
					{
						hitPreyObstacle = true;
						ReverseDir(prey[i].dir);
						break;
					}
				}

				if (!hitPreyObstacle)
				{
					prey[i].rt = nextPrey;
				}

				if (IntersectRect(&compareRt, &packMan[0].rt, &prey[i].rt))
				{
					packMan[0].color = prey[i].preyColor;
					InflateRect(&packMan[0].rt, dx, dy);
					prey.erase(prey.begin() + i);
					AddPrey();
				}
			}

			for (int i = 0; i < obsCnt; ++i) {
				if (obs[i].create && IntersectRect(&compareRt, &packMan[0].rt, &obs[i].rt))
				{
					ReverseDir(packMan[0].dir);
				}
			}

			SavePackManTrace();
			MoveTwinPackMan();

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

		// 펙맨
		for (int i = 0; i < (int)packMan.size(); ++i)
		{
			PackMan drawPackMan = packMan[i];
			if (i == 0)
			{
				int lift = GetJumpLift();
				OffsetRect(&drawPackMan.rt, 0, -lift);
				InflateRect(&drawPackMan.rt, lift / 4, lift / 4);
			}
			DrawPackMan(mDC, drawPackMan, movePack);
		}

		for (int i = 0; i < (int)bullet.size(); ++i) {
			int left = bullet[i].rt.left;
			int right = bullet[i].rt.right;
			int top = bullet[i].rt.top;
			int bottom = bullet[i].rt.bottom;

			Ellipse(mDC, left, top, right, bottom);
		}

		// 장애물
		for (int i = 0; i < obsCnt; ++i) {
			if (obs[i].create)
			{
				HBRUSH obsBrush, oldOBrush;
				obsBrush = CreateSolidBrush(obs[i].obsColor);
				oldOBrush = (HBRUSH)SelectObject(mDC, (HBRUSH)obsBrush);

				Rectangle(mDC, obs[i].rt.left, obs[i].rt.top, obs[i].rt.right, obs[i].rt.bottom);

				SelectObject(mDC, oldOBrush);
				DeleteObject(obsBrush);
			}
		}

		//	먹이
		for (int i = 0; i < (int)prey.size(); ++i) {
			if (prey[i].create)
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

