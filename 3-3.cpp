#include <windows.h>
#include <vector>
#include <random>

using namespace std;
const int bSize = 40;
const int itemCnt = 20;
const int max_row = 40;
const int max_col = 40;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-3";

random_device rd;
mt19937 gen(rd());
uniform_int_distribution <int> uip(0, 39);  // 좌표 설정
uniform_int_distribution <int> uipm(0, 3);  // player_move를 정해줌

enum Board_Status {
	CLEAR,  // 빈칸
	PLAYER, // 주인공 칸
	ITEM,   // 아이템
	TAIL,   // 꼬리
	OBSTACLE    // 장애물
};

enum Player_status {
	SEPARATE_TAIL,  // 꼬리가 분리된 상태
	ADD_TAIL    // 꼬리와 합쳐진 상태
};

enum Direct {   // 방향
	RIGHT,
	UP,
	LEFT,
	DOWN
};

struct Board {
	char plate[bSize][bSize]{};   //보드판
	int start_x{};  // x 시작 위치
	int start_y{};  // y 시작 위치
	int cellSize{}; // 한칸의 크기
	Board_Status status[bSize][bSize]{};   // 현재 칸의 상태
};

struct Player {
	int pos_X{};
	int pos_Y{};
	int center_x{};
	int center_y{};
	int radius{};   // 원이므로 반지름을 구함
	int speed{};
	Direct player_direct;
	COLORREF color{};
	Player_status status;
};

struct Item {
	int pos_X{};
	int pos_Y{};
	int move_num{};  // 1번부터 5번까지 어떤 방식을 따를지.
	COLORREF color{};
	Direct item_move;
	bool active = false;  // 부딫히면 true로 바꿈
};

COLORREF MakeRandomColor() {
	uniform_int_distribution <int> uic(0, 255);
	return RGB(uic(gen), uic(gen), uic(gen));
}

void Player_Set(Player& p, const Board& b) {
	// 플레이어 좌표 설정
	p.pos_X = uip(gen);
	p.pos_Y = uip(gen);
	p.radius = b.cellSize / 2;  // 반지름은 한칸 크기의 절반
	p.center_x = p.pos_X * b.cellSize + p.radius;
	p.center_y = p.pos_Y * b.cellSize + p.radius;
	p.speed = 10;
	p.color = MakeRandomColor();
	p.player_direct = (Direct)uipm(gen);
}

//bool checkPos(const Player& p, const int x, const int y) {
//    if (p.pos_Y == y && p.pos_X == x) return true;  // 같으면 true
//    else return false;
//}

void Item_Set(Item& it, const Player& p) {
	uniform_int_distribution<int> uIn(1, 5);

	int set_x = p.pos_X;
	int set_y = p.pos_Y;

	while (set_x == p.pos_X && set_y == p.pos_Y) {
		set_x = uip(gen);
		set_y = uip(gen);
	}

	it.pos_X = set_x;
	it.pos_Y = set_y;
	it.color = MakeRandomColor();
	it.move_num = uIn(gen);
	it.item_move = (Direct)uipm(gen);
}

void Init_cells(Board& b, const Player& p, const Item& it) {
	for (int i = 0; i < bSize; ++i) {
		for (int k = 0; k < bSize; ++k) {
			if (i == p.pos_Y && k == p.pos_X) {
				b.status[i][k] = PLAYER;
			}
			else if (i == it.pos_Y && k == it.pos_X) {
				b.status[i][k] = ITEM;
			}
		}
	}
}

void Init_Board(Board& b, const std::vector<Player>& players, const Item item[]) {
	for (int i = 0; i < bSize; ++i) {
		for (int k = 0; k < bSize; ++k) {
			b.status[i][k] = CLEAR;
		}
	}

	for (size_t i = 0; i < players.size(); ++i) {
		if (players[i].pos_Y >= 0 && players[i].pos_Y < bSize &&
			players[i].pos_X >= 0 && players[i].pos_X < bSize) {
			b.status[players[i].pos_Y][players[i].pos_X] = PLAYER;
		}
	}

	for (int i = 0; i < itemCnt; ++i) {
		if (item[i].active == false) continue;

		if (item[i].pos_Y >= 0 && item[i].pos_Y < bSize &&
			item[i].pos_X >= 0 && item[i].pos_X < bSize) {
			b.status[item[i].pos_Y][item[i].pos_X] = ITEM;
		}
	}
}

// 움직임 구현
bool Can_Move(int nextX, int nextY) {
	if (nextX > bSize - 1 || nextY > bSize - 1) return false;
	else if (nextX < 0 || nextY < 0) return false;
	else return true;
}

void Update_Pos(Player& p, const Board& b) {
	p.center_x = p.pos_X * b.cellSize + p.radius;
	p.center_y = p.pos_Y * b.cellSize + p.radius;
}

void Move_Up(Player& p) {
	int next_y = p.pos_Y - 1;
	int next_x = p.pos_Y + 1;
	if (next_y <= 0 && next_x < bSize - 1) {
		p.pos_X = next_x;
		p.player_direct = DOWN;
	}
	else {
		p.pos_Y = next_y;
	}

}
void Move_RIGHT(Player& p) {

	int next_y = p.pos_Y + 1;
	int next_x = p.pos_Y + 1;
	if (next_y < bSize - 1 && next_x < bSize - 1) {
		p.pos_X = next_x;
		p.player_direct = LEFT;
	}
	else {
		p.pos_Y = next_y;
	}
}

void Move_DOWN(Player& p) {

	int next_y = p.pos_Y + 1;
	int next_x = p.pos_Y + 1;
	if (next_y >= bSize - 1  && next_x < bSize - 1) {
		p.pos_X = next_x;
		p.player_direct = UP;
	}
	else {
		p.pos_Y = next_y;
	}
}

void Move_LEFT(Player& p) {

	int next_y = p.pos_Y + 1;
	int next_x = p.pos_Y + 1;
	if (next_y >= bSize - 1  && next_x <= 0) {
		p.pos_Y = next_y;
		p.player_direct = RIGHT;
	}
	else {
		p.pos_X = next_x;
	}
}




LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	HBRUSH hBrush, oldBrush;

	static Board board{};
	static std::vector<Player> players;   // 이름도 복수형으로 바꾸는 게 덜 헷갈림
	static Item item[itemCnt];

	switch (msg) {
	case WM_CREATE: {
		RECT rt{};
		GetClientRect(hWnd, &rt);
		board.cellSize = min((rt.right - rt.left), (rt.bottom - rt.top)) / bSize;
		SetTimer(hWnd, 1, 100, NULL);
		break;
	}

	case WM_CHAR: {
		switch (wParam) {
		case 's': {
			// 처음 시작할 때 머리 1개 생성
			players.clear();
			players.push_back(Player{});

			Player_Set(players[0], board);     // vector 전체가 아니라 첫 번째 원소
			for (int i = 0; i < itemCnt; ++i) {
				Item_Set(item[i], players[0]);
			}
			Init_Board(board, players, item);  // vector 버전으로 바꿔야 함

			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		case 'q': {
			PostQuitMessage(0);
			return 0;
		}
		}
		break;
	}
	case WM_TIMER:
	{

	}
	case WM_KEYDOWN: {
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		// 1. 보드판 그리기
		for (int i = 0; i < bSize; ++i) {
			int top = rt.top + i * board.cellSize;
			int bottom = top + board.cellSize;

			for (int k = 0; k < bSize; ++k) {
				int left = rt.left + k * board.cellSize;
				int right = left + board.cellSize;
				Rectangle(hDC, left, top, right, bottom);
			}
		}

		// 2. 플레이어(머리 + 나중에 꼬리까지 가능) 출력
		for (size_t i = 0; i < players.size(); ++i) {
			hBrush = CreateSolidBrush(players[i].color);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int p_left = players[i].center_x - players[i].radius;
			int p_top = players[i].center_y - players[i].radius;
			int p_right = players[i].center_x + players[i].radius;
			int p_bottom = players[i].center_y + players[i].radius;

			Ellipse(hDC, p_left, p_top, p_right, p_bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		// 3. 아이템 출력
		for (int i = 0; i < itemCnt; ++i) {

			hBrush = CreateSolidBrush(item[i].color);
			oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			int left = board.start_x + item[i].pos_X * board.cellSize;
			int top = board.start_y + item[i].pos_Y * board.cellSize;
			int right = left + board.cellSize;
			int bottom = top + board.cellSize;

			Rectangle(hDC, left, top, right, bottom);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		return 0;
	}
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
	WndClass.lpszMenuName = NULL;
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

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return 0;
}