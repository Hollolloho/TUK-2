#include <windows.h>
#include <vector>
#include <random>

using namespace std;

// --- 전역 상수 및 설정 ---
const int bSize = 30;       // 30x30 보드
const int startItemCnt = 60;// 시작 아이템 개수
const int returnCnt = 4;
HINSTANCE g_hInst;
LPCTSTR lpszClass = L"WonTris";
LPCTSTR lpszWindowName = L"WindowProgramming";

random_device rd;
mt19937 gen(rd());

// 4가지 색상 팔레트 (빨강, 초록, 파랑, 노랑)
COLORREF palette[4] = {
	RGB(255, 50, 50),   // Red
	RGB(50, 255, 50),   // Green
	RGB(50, 50, 255),   // Blue
	RGB(255, 255, 50)   // Yellow
};

// --- 열거형 및 구조체 ---
enum BlockType {
	EMPTY,      // 빈칸
	ITEM,       // 아이템
	SETTLED     // 바닥에 굳은 블록
};


struct BoardCell {
	BlockType type;
	COLORREF color;
};

struct TailNode {
	int x, y;
	COLORREF color;
};

struct Player {
	int x, y;
	COLORREF color;
	vector<TailNode> tail;
};

// --- 전역 변수 ---
BoardCell board[bSize][bSize];
Player player;
int cellSize = 20;  // WM_CREATE에서 화면 크기에 맞춰 재설정됨

// --- 핵심 로직 함수 ---

// 1. 랜덤 색상 뽑기
COLORREF GetRandomColor() {
	uniform_int_distribution<int> uic(0, 3);
	return palette[uic(gen)];
}

// 2. 플레이어 스폰 (맨 위 중앙)
void SpawnPlayer() {
	player.x = bSize / 2;
	player.y = 0;
	player.color = RGB(232, 217, 255);
	player.tail.clear();
}

// 3. 게임 초기화 (시작, 혹은 'r' 리셋)
void InitGame() {
	// 보드 초기화
	for (int y = 0; y < bSize; ++y) {
		for (int x = 0; x < bSize; ++x) {
			board[y][x].type = EMPTY;
			board[y][x].color = RGB(255, 255, 255);
		}
	}

	// 아이템 60개 랜덤 배치
	uniform_int_distribution<int> pos(0, bSize - 1);
	int itemsPlaced = 0;
	while (itemsPlaced < startItemCnt) {
		int rx = pos(gen);
		int ry = pos(gen);
		// 스폰 위치(상단 중앙)와 겹치지 않게
		if (board[ry][rx].type == EMPTY && !(rx == bSize / 2 && ry == 0)) {
			board[ry][rx].type = ITEM;
			board[ry][rx].color = GetRandomColor();
			++itemsPlaced;
		}
	}

	SpawnPlayer();
}

// 4. 줄 삭제 로직 (같은 색으로 한 줄이 꽉 찼을 때)
void CheckLineClear() {
	for (int y = bSize - 1; y >= 0; --y) {
		bool isFull = true;
		bool isSameColor = true;
		COLORREF firstColor = board[y][0].color;

		for (int x = 0; x < bSize; ++x) {
			if (board[y][x].type != SETTLED) {
				isFull = false;
				break;
			}
			if (board[y][x].color != firstColor) {
				isSameColor = false;
			}
		}

		// 한 줄이 모두 SETTLED 상태이고 색이 같다면 삭제 후 내리기
		if (isFull && isSameColor) {
			for (int ty = y; ty > 0; --ty) {
				for (int tx = 0; tx < bSize; ++tx) {
					board[ty][tx] = board[ty - 1][tx];
				}
			}
			// 맨 윗줄은 비우기
			for (int tx = 0; tx < bSize; ++tx) {
				board[0][tx].type = EMPTY;
			}
			y++; // 줄이 내려왔으므로 현재 줄(y)을 다시 검사
		}
	}
}

// 5. 플레이어 안착 (보드에 굳어짐)
void SettlePlayer() {

	for (const auto& t : player.tail) {
		int settle_y = t.y;
		int settle_x = t.x;
		if (settle_y >= 0 && settle_y < bSize && settle_x >= 0 && settle_x < bSize) {
			board[settle_y][settle_x].type = SETTLED;
			board[settle_y][settle_x].color = t.color;
		}
	}

	CheckLineClear();
	SpawnPlayer(); // 새 플레이어 등장
}

void MovePlayer(int dx, int dy) {
	int nx = player.x + dx;
	int ny = player.y + dy;

	// 1. 머리 이동 가능 검사
	if (nx < 0 || nx >= bSize || ny < 0 || ny >= bSize + 1) {
		if (dy > 0) SettlePlayer();
		return;
	}

	if (board[ny][nx].type == SETTLED) {
		if (dy > 0) SettlePlayer();
		return;
	}

	// 2. 꼬리들도 같은 방향으로 이동 가능한지 검사
	for (const auto& t : player.tail) {
		int tx = t.x + dx;
		int ty = t.y + dy;

		if (tx < 0 || tx >= bSize || ty < 0 || ty >= bSize) {
			if (dy > 0) SettlePlayer();
			return;
		}

		if (board[ty][tx].type == SETTLED) {
			if (dy > 0) SettlePlayer();
			return;
		}
	}

	// 3. 아이템 획득 검사
	bool ateItem = false;
	COLORREF ateColor = RGB(0, 0, 0);

	if (board[ny][nx].type == ITEM) {
		ateItem = true;
		ateColor = board[ny][nx].color;
		board[ny][nx].type = EMPTY;
	}

	// 4. 새 꼬리를 붙일 위치 저장
	int addX = player.x;
	int addY = player.y;

	if (!player.tail.empty()) {
		addX = player.tail.back().x;
		addY = player.tail.back().y;
	}

	// 5. 머리 이동
	player.x = nx;
	player.y = ny;

	// 6. 꼬리도 같은 방향으로 같이 이동
	for (auto& t : player.tail) {
		t.x += dx;
		t.y += dy;
	}

	// 7. 아이템을 먹었다면 기존 꼬리 끝 위치에 새 꼬리 추가
	if (ateItem) {
		player.tail.push_back({ addX, addY, ateColor });
	}
}

// 7. 시계방향 90도 회전
void RotatePlayer() {
	bool canRotate = true;
	vector<TailNode> tempTail = player.tail;

	// 머리(player.x, player.y)를 기준으로 회전
	for (auto& t : tempTail) {
		int nx = player.x - (t.y - player.y);
		int ny = player.y + (t.x - player.x);

		// 회전한 위치가 보드 밖이거나 이미 굳은 블록이면 회전 취소
		if (nx < 0 || nx >= bSize || ny < 0 || ny >= bSize || board[ny][nx].type == SETTLED) {
			canRotate = false;
			break;
		}
		t.x = nx;
		t.y = ny;
	}

	if (canRotate) {
		player.tail = tempTail;
	}
}

// --- 윈도우 프로시저 ---
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	HBRUSH hBrush, oldBrush;
	static int returnFlag[4];
	switch (msg) {
	case WM_CREATE: {
		RECT rt;
		GetClientRect(hWnd, &rt);
		cellSize = min(rt.right, rt.bottom) / bSize;
		//for(int i = 0; i < )
		InitGame();
		SetTimer(hWnd, 1, 300, NULL); // 0.3초마다 자동 하강
		break;
	}

	case WM_ERASEBKGND:
		return 1; // 더블 버퍼링: 깜빡임 방지를 위해 배경 지우기 무시

	case WM_TIMER:
		MovePlayer(0, 1); // 아래로 한 칸씩 떨어짐
		
		InvalidateRect(hWnd, NULL, TRUE);
		break;

	case WM_KEYDOWN:
		switch (wParam) {
		case VK_LEFT:  MovePlayer(-1, 0); break;
		case VK_RIGHT: MovePlayer(1, 0);  break;
		case VK_UP:    MovePlayer(0, -1); break; // 상하좌우 이동 가능 규칙
		case VK_DOWN:  MovePlayer(0, 1);  break;
		case VK_RETURN:
		{
			RotatePlayer();
			break; // 엔터키: 회전
		}
		}
		InvalidateRect(hWnd, NULL, TRUE);
		break;

	case WM_CHAR:
		if (wParam == 'r' || wParam == 'R') {
			InitGame();
			InvalidateRect(hWnd, NULL, TRUE);
		}
		else if (wParam == 'q' || wParam == 'Q') {
			PostQuitMessage(0);
		}
		break;

	case WM_LBUTTONDOWN: { // 좌클릭: 아이템 생성
		int cx = LOWORD(lParam) / cellSize;
		int cy = HIWORD(lParam) / cellSize;
		if (cx >= 0 && cx < bSize && cy >= 0 && cy < bSize && board[cy][cx].type == EMPTY) {
			board[cy][cx].type = ITEM;
			board[cy][cx].color = GetRandomColor();
			InvalidateRect(hWnd, NULL, TRUE);
		}
		break;
	}

	case WM_RBUTTONDOWN: { // 우클릭: 아이템 삭제
		int cx = LOWORD(lParam) / cellSize;
		int cy = HIWORD(lParam) / cellSize;
		if (cx >= 0 && cx < bSize && cy >= 0 && cy < bSize && board[cy][cx].type == ITEM) {
			board[cy][cx].type = EMPTY;
			InvalidateRect(hWnd, NULL, TRUE);
		}
		break;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
		RECT rt;
		GetClientRect(hWnd, &rt);

		// --- 더블 버퍼링 시작 ---
		HDC hMemDC = CreateCompatibleDC(hDC);
		HBITMAP hBitmap = CreateCompatibleBitmap(hDC, rt.right, rt.bottom);
		HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);

		HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240)); // 연회색 배경
		FillRect(hMemDC, &rt, bgBrush);
		DeleteObject(bgBrush);

		// 1. 보드 그리기 (빈칸/아이템/굳은블록)
		for (int y = 0; y < bSize; ++y) {
			for (int x = 0; x < bSize; ++x) {
				int left = x * cellSize;
				int top = y * cellSize;
				int right = left + cellSize;
				int bottom = top + cellSize;

				if (board[y][x].type == SETTLED) {
					hBrush = CreateSolidBrush(board[y][x].color);
					oldBrush = (HBRUSH)SelectObject(hMemDC, hBrush);
					Rectangle(hMemDC, left, top, right, bottom);
					SelectObject(hMemDC, oldBrush);
					DeleteObject(hBrush);
				}
				else if (board[y][x].type == ITEM) {
					hBrush = CreateSolidBrush(board[y][x].color);
					oldBrush = (HBRUSH)SelectObject(hMemDC, hBrush);
					// 아이템은 네모 칸보다 약간 작게 그림
					Rectangle(hMemDC, left + 4, top + 4, right - 4, bottom - 4);
					SelectObject(hMemDC, oldBrush);
					DeleteObject(hBrush);
				}
				else {
					// 빈칸 격자 라인만 살짝 그림
					HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(220, 220, 220));
					HPEN oldPen = (HPEN)SelectObject(hMemDC, gridPen);
					Rectangle(hMemDC, left, top, right, bottom);
					SelectObject(hMemDC, oldPen);
					DeleteObject(gridPen);
				}
			}
		}

		// 2. 플레이어 머리 그리기 (원)
		hBrush = CreateSolidBrush(player.color);
		oldBrush = (HBRUSH)SelectObject(hMemDC, hBrush);
		Ellipse(hMemDC, player.x * cellSize, player.y * cellSize,
			(player.x + 1) * cellSize, (player.y + 1) * cellSize);
		SelectObject(hMemDC, oldBrush);
		DeleteObject(hBrush);

		// 3. 플레이어 꼬리 그리기 (원)
		for (const auto& t : player.tail) {
			hBrush = CreateSolidBrush(t.color);
			oldBrush = (HBRUSH)SelectObject(hMemDC, hBrush);
			Ellipse(hMemDC, t.x * cellSize, t.y * cellSize,
				(t.x + 1) * cellSize, (t.y + 1) * cellSize);
			SelectObject(hMemDC, oldBrush);
			DeleteObject(hBrush);
		}

		// --- 더블 버퍼링 복사 및 해제 ---
		BitBlt(hDC, 0, 0, rt.right, rt.bottom, hMemDC, 0, 0, SRCCOPY);
		SelectObject(hMemDC, hOldBitmap);
		DeleteObject(hBitmap);
		DeleteDC(hMemDC);

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
		KillTimer(hWnd, 1);
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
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
	WndClass.lpszClassName = lpszClass;

	RegisterClassEx(&WndClass);

	hWnd = CreateWindow(lpszClass, lpszWindowName, WS_OVERLAPPEDWINDOW,
		100, 100, 620, 640, // 30x30 격자가 여유있게 들어가는 해상도
		NULL, NULL, hInstance, NULL);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return 0;
}