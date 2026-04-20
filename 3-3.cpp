#include "3-3.h"

using namespace std;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-3";

random_device rd;
mt19937 gen(rd());
uniform_int_distribution <int> uip(0, 39);  // 좌표 설정
uniform_int_distribution <int> uipm(0, 3);  // player_move를 정해줌

COLORREF MakeRandomColor() {
	uniform_int_distribution <int> uic(0, 255);
	return RGB(uic(gen), uic(gen), uic(gen));
}


// 초기 세팅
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
	p.shape = CIRCLE;
}

void Item_Set(Item& it, const Player& p, const Board& b) {
	uniform_int_distribution<int> uIn(1, 5);

	int set_x = p.pos_X;
	int set_y = p.pos_Y;

	while (set_x == p.pos_X && set_y == p.pos_Y) {
		set_x = uip(gen);
		set_y = uip(gen);
	}
	it.pos_X = set_x;
	it.pos_Y = set_y;
	it.item_size = b.cellSize;
	it.color = MakeRandomColor();
	it.grow = true;
	it.move_num = uIn(gen);
	it.active = false;
	it.attached = false;

	if (it.move_num == 1) {
		it.move = RIGHT;
	}
	else if (it.move_num == 2) {
		it.move = UP;
	}
	else if (it.move_num == 3) {
		it.move = UP;
	}
	else if (it.move_num == 4) {
		it.move = PAUSE;
	}
	else if (it.move_num == 5) {
		it.move = ITEMSIZE;
	}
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

// 장애물
void Init_Obstacle(Board& b, Item& ob, const int mx, const int my) {
	int posX = mx / b.cellSize;
	int posY = my / b.cellSize;

	if (posX < 0 || posX >= bSize || posY < 0 || posY >= bSize) return;

	if (b.status[posY][posX] == CLEAR)
	{
		b.status[posY][posX] = OBSTACLE;
		ob.pos_X = posX;
		ob.pos_Y = posY;
		ob.color = RGB(0, 0, 0);	// 장애물은 검은색
	}
	else return;
}

// 아이템 먹기
void Item_Left(Item& it) {
	int next_X = it.pos_X - 1;
	if (next_X < 0) {
		it.move = RIGHT;
	}
	else {
		it.pos_X = next_X;
	}
}

void Item_Right(Item& it) {
	int next_X = it.pos_X + 1;
	if (next_X >= bSize) {
		it.move = LEFT;
	}
	else {
		it.pos_X = next_X;
	}
}

void Item_Up(Item& it) {
	int next_Y = it.pos_Y - 1;
	if (next_Y < 0) {
		it.move = DOWN;
	}
	else {
		it.pos_Y = next_Y;
	}
}

void Item_Down(Item& it) {
	int next_Y = it.pos_Y + 1;
	if (next_Y >= bSize) {
		it.move = UP;
	}
	else {
		it.pos_Y = next_Y;
	}
}
void Rect_Move(Item& it) {
	if (it.move == UP)
	{
		it.pos_Y -= 1;
		it.move = RIGHT;
	}
	else if (it.move == RIGHT) {
		it.pos_X += 1;
		it.move = DOWN;
	}
	else if (it.move == DOWN) {
		it.pos_Y += 1;
		it.move = LEFT;
	}
	else if (it.move == LEFT) {
		it.pos_X -= 1;
		it.move = UP;
	}
}
// 아이템 판정
void Check_Item(Item it[], vector<Player>& p, Board& b) {
	if (p.empty()) return;

	int set_x{};
	int set_y{};

	for (int i = 0; i < itemCnt; ++i) {
		if (!it[i].active && it[i].attached) continue;

		if (it[i].pos_X == p[0].pos_X &&
			it[i].pos_Y == p[0].pos_Y)
		{
			int it_x = it[i].pos_X;
			int it_y = it[i].pos_Y;

			if (it[i].active) continue;
			else { it[i].active = true; }

			bool flag = true;
			while (flag) {
				set_x = uip(gen);
				set_y = uip(gen);
				if (b.status[set_y][set_x] == CLEAR) {
					b.status[set_y][set_x] = ITEM;
					b.status[it_y][it_x] = CLEAR;
					flag = false;
				}
			}
			it[i].pos_X = set_x;
			it[i].pos_Y = set_y;
		}
	}
}

void Eat_Item(Item it[], vector<Player>& p, const Board& b) {
	for (int i = 0; i < itemCnt; ++i) {
		if (it[i].active) {

			if (it[i].move_num == 1)
			{ 
				if (it[i].move == RIGHT) { Item_Right(it[i]); }
				else if (it[i].move == LEFT) { Item_Left(it[i]); }
				
			}
			else if(it[i].move_num == 2)
			{
				if (it[i].move == UP) { Item_Up(it[i]); }
				else if (it[i].move == DOWN) { Item_Down(it[i]); }
			}
			else if (it[i].move_num == 3) 
			{
				Rect_Move(it[i]); 
			}
			else if (it[i].move == PAUSE) {}
			else if (it[i].move == ITEMSIZE) {
				int minSize = b.cellSize / 2;
				int maxSize = b.cellSize + 15;
				int step = 2;

				if (it[i].grow) {
					it[i].item_size += step;
					if (it[i].item_size >= maxSize) {
						it[i].item_size = maxSize;
						it[i].grow = false;
					}
				}
				else {
					it[i].item_size -= step;
					if (it[i].item_size <= minSize) {
						it[i].item_size = minSize;
						it[i].grow = true;
					}
				}
			}
		}
	}
}

// 꼬리추가
void Set_Tail(vector<Player>& p) {
	p.push_back(Player{});
	p.back().pos_X = p[0].pos_X;
	p.back().pos_Y = p[0].pos_Y;
	p.back().radius = p[0].radius - 1;
	p.back().color = p[0].color;
}

void Follow_Body(vector<Player>& p, const vector<int>& oldX, const vector<int>& oldY) {
	for (size_t i = 1; i < p.size(); ++i) {
		p[i].pos_X = oldX[i - 1];
		p[i].pos_Y = oldY[i - 1];
	}

	for (size_t i = p.size() - 1; i >= 1; --i) {
		p[i].color = p[i - 1].color;
	}
}

void Add_Tail(Item it[], vector<Player>& p) {
	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i) {
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	for (int i = 0; i < itemCnt; ++i) {
		if (it[i].active && !it[i].attached) {
			if (it[i].pos_X == p[0].pos_X && it[i].pos_Y == p[0].pos_Y) {
				it[i].attached = true;
				it[i].active = false;
				p[0].color = it[i].color;
				Set_Tail(p);
				Follow_Body(p, oldX, oldY);
			}
		}
	}
}

// 움직임 구현
void Update_Pos(vector<Player>& p, const Board& b) {
	for (size_t i = 0; i < p.size(); ++i) {
		p[i].center_x = b.start_x + p[i].pos_X * b.cellSize + p[i].radius;
		p[i].center_y = b.start_y + p[i].pos_Y * b.cellSize + p[i].radius;
	}
}

// 점프
void Player_Jump(vector<Player>& p, const Board& b) {
	Player& head = p[0];	// 참조로 선언하여 값을 바꿀 수 있게함

	// 위치 기억용
	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i)
	{
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	if (head.player_direct == RIGHT)
	{
		int next_y = p[0].pos_Y - 1;	//위로 수직방향. -1 해줌
		// 위치 판정
		if (next_y >= 0 && b.status[next_y][head.pos_X] != OBSTACLE) {
			head.pos_Y = next_y;
			Move_Right(p, b);
			Follow_Body(p, oldX, oldY);
		}
		// 아니면 아무일도 안일어남
		else {}
	}
	else if (head.player_direct == LEFT)
	{

	}
	else if (head.player_direct == UP || head.player_direct == DOWN) 
	{
		int next_x = head.pos_X + 1;
		if (next_x <= bSize - 1 && b.status[head.pos_Y][next_x] != OBSTACLE) {
			head.pos_X = next_x;
			Follow_Body(p, oldX, oldY);
		}
		else {};
	}
}

// A키 구현

void Press_A(vector<Player>& p, const Board& b) {

}


// 상하좌우 이동
void Move_Up(vector<Player>& p, const Board& b) {
	if (p.empty()) return;

	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i) {
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	Player& head = p[0];

	int next_y = head.pos_Y - 1;
	int next_x = head.pos_X + 1;

	if (next_y < 0) {
		if (next_x < bSize) {
			head.pos_X = next_x;
			head.player_direct = DOWN;
		}
		else {
			head.pos_X = 0;
			head.pos_Y = 0;
		}
	}
	else if (b.status[next_y][head.pos_X] == OBSTACLE) {
		head.player_direct = DOWN;
	}
	else {
		head.pos_Y = next_y;
	}

	Follow_Body(p, oldX, oldY);
	Update_Pos(p, b);
}

void Move_Right(vector<Player>& p, const Board& b) {
	if (p.empty()) return;

	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i) {
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	Player& head = p[0];

	int next_x = head.pos_X + 1;
	int next_y = head.pos_Y + 1;

	if (next_x >= bSize) {
		if (next_y < bSize) {
			head.pos_Y = next_y;
			head.player_direct = LEFT;
		}
		else {
			head.pos_X = 0;
			head.pos_Y = 0;
		}
	}
	else if (b.status[head.pos_Y][next_x] == OBSTACLE) {
		head.player_direct = LEFT;
	}
	else {
		head.pos_X = next_x;
	}

	Follow_Body(p, oldX, oldY);
	Update_Pos(p, b);
}

void Move_Down(vector<Player>& p, const Board& b) {
	if (p.empty()) return;

	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i) {
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	Player& head = p[0];

	int next_y = head.pos_Y + 1;
	int next_x = head.pos_X + 1;

	if (next_y >= bSize) {
		if (next_x < bSize) {
			head.pos_X = next_x;
			head.player_direct = UP;
		}
		else {
			head.pos_X = 0;
			head.pos_Y = 0;
		}
	}
	else if (b.status[next_y][head.pos_X] == OBSTACLE) {
		head.player_direct = UP;
	}
	else {
		head.pos_Y = next_y;
	}

	Follow_Body(p, oldX, oldY);
	Update_Pos(p, b);
}

void Move_Left(vector<Player>& p, const Board& b) {
	if (p.empty()) return;

	vector<int> oldX(p.size());
	vector<int> oldY(p.size());

	for (size_t i = 0; i < p.size(); ++i) {
		oldX[i] = p[i].pos_X;
		oldY[i] = p[i].pos_Y;
	}

	Player& head = p[0];

	int next_x = head.pos_X - 1;
	int next_y = head.pos_Y + 1;

	if (next_x < 0) {
		if (next_y < bSize) {
			head.pos_Y = next_y;
			head.player_direct = RIGHT;
		}
		else {
			head.pos_X = 0;
			head.pos_Y = 0;
		}
	}
	else if (b.status[head.pos_Y][next_x] == OBSTACLE) {
		head.player_direct = RIGHT;
	}
	else {
		head.pos_X = next_x;
	}

	Follow_Body(p, oldX, oldY);
	Update_Pos(p, b);
}

// 화살표 이동
void Right_Arrow(Player& p) {
	p.player_direct = RIGHT;
}
void Up_Arrow(Player& p) {
	p.player_direct = UP;
}
void Left_Arrow(Player& p) {
	p.player_direct = LEFT;
}
void Down_Arrow(Player& p) {
	p.player_direct = DOWN;
}


// ------------------------------
// 더블버퍼링용: 실제 게임 장면을 메모리 DC에 그리는 함수
// ------------------------------
void DrawGameScene(HDC hdc, const RECT& rt, const Board& board,
	const vector<Player>& players, const Item item[], const Item obstacle[])
{
	HBRUSH hBrush{}, oldBrush{};

	// 배경 먼저 한 번만 채움
	FillRect(hdc, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

	// 1. 보드판 그리기
	for (int i = 0; i < bSize; ++i) {
		int top = rt.top + i * board.cellSize;
		int bottom = top + board.cellSize;

		for (int k = 0; k < bSize; ++k) {
			int left = rt.left + k * board.cellSize;
			int right = left + board.cellSize;
			Rectangle(hdc, left, top, right, bottom);
		}
	}

	// 2. 플레이어 출력
	if (!players.empty()) {
		if (players[0].shape == CIRCLE)
		{
			for (size_t i = 0; i < players.size(); ++i) {
				hBrush = CreateSolidBrush(players[i].color);
				oldBrush = (HBRUSH)SelectObject(hdc, hBrush);

				int p_left = players[i].center_x - players[i].radius;
				int p_top = players[i].center_y - players[i].radius;
				int p_right = players[i].center_x + players[i].radius;
				int p_bottom = players[i].center_y + players[i].radius;

				Ellipse(hdc, p_left, p_top, p_right, p_bottom);

				SelectObject(hdc, oldBrush);
				DeleteObject(hBrush);
			}
		}
		else
		{
			POINT pt[3]{};
			hBrush = CreateSolidBrush(players[0].color);
			oldBrush = (HBRUSH)SelectObject(hdc, hBrush);

			pt[0] = { players[0].center_x, players[0].center_y };
			pt[1] = { players[0].center_x - players[0].radius , players[0].center_y + players[0].radius };
			pt[2] = { players[0].center_x + players[0].radius , players[0].center_y + players[0].radius };
			Polygon(hdc, pt, 3);

			SelectObject(hdc, oldBrush);
			DeleteObject(hBrush);
		}
	}
	// 3. 아이템 출력
	for (int i = 0; i < itemCnt; ++i) {
		if (!item[i].attached) {
			hBrush = CreateSolidBrush(item[i].color);
			oldBrush = (HBRUSH)SelectObject(hdc, hBrush);

			int cellLeft = board.start_x + item[i].pos_X * board.cellSize;
			int cellTop = board.start_y + item[i].pos_Y * board.cellSize;

			int centerX = cellLeft + board.cellSize / 2;
			int centerY = cellTop + board.cellSize / 2;

			int half = item[i].item_size / 2;

			int left = centerX - half;
			int top = centerY - half;
			int right = centerX + half;
			int bottom = centerY + half;

			Rectangle(hdc, left, top, right, bottom);

			SelectObject(hdc, oldBrush);
			DeleteObject(hBrush);
		}
	}

	// 4. 장애물 출력
	for (int i = 0; i < itemCnt; ++i)
	{
		HBRUSH obsBrush = CreateSolidBrush(obstacle[i].color);
		HBRUSH oldObsBrush = (HBRUSH)SelectObject(hdc, obsBrush);

		int cellLeft = board.start_x + obstacle[i].pos_X * board.cellSize;
		int cellTop = board.start_y + obstacle[i].pos_Y * board.cellSize;

		int centerX = cellLeft + board.cellSize / 2;
		int centerY = cellTop + board.cellSize / 2;

		int half = board.cellSize / 2;

		int left = centerX - half;
		int top = centerY - half;
		int right = centerX + half;
		int bottom = centerY + half;

		Rectangle(hdc, left, top, right, bottom);

		SelectObject(hdc, oldObsBrush);
		DeleteObject(obsBrush);
	}
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;

	static Board board{};
	static std::vector<Player> players;
	static Item item[itemCnt];
	static Item obstacle[itemCnt];
	static int mx{};
	static int my{};
	static int rx{};
	static int ry{};
	static int obsNum{};
	static int speed = 100;
	static bool start = false;
	static bool push_a = false;

	switch (msg) {
	case WM_CREATE: {
		RECT rt{};
		GetClientRect(hWnd, &rt);
		board.start_x = 0;
		board.start_y = 0;
		board.cellSize = min((rt.right - rt.left), (rt.bottom - rt.top)) / bSize;
		SetTimer(hWnd, 1, speed, NULL);
		break;
	}

	// 더블버퍼링 사용할 때 배경을 시스템이 따로 지우지 않게 막음
	case WM_ERASEBKGND:
		return 1;

	case WM_CHAR: {
		switch (wParam) {
		case 's': {
			players.clear();
			players.push_back(Player{});

			Player_Set(players[0], board);
			Update_Pos(players, board);

			for (int i = 0; i < itemCnt; ++i) {
				Item_Set(item[i], players[0], board);
			}

			Init_Board(board, players, item);
			start = true;

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case 'j':
		{
			Player_Jump(players, board);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case 'a':
		{
			

			if (!push_a) 
			{
				push_a != push_a;
				SetTimer(hWnd, 1, 10, NULL);

			}
			else
			{
				push_a != push_a;
			}
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case 'q': {
			PostQuitMessage(0);
			return 0;
		}
		}
		break;
	}

	case WM_KEYDOWN: {
		if (players.empty()) break;

		switch (wParam) {
		case VK_RIGHT:
		{
			Right_Arrow(players[0]);
			Update_Pos(players, board);

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case VK_LEFT:
		{
			Left_Arrow(players[0]);
			Update_Pos(players, board);

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case VK_DOWN:
		{
			Down_Arrow(players[0]);
			Update_Pos(players, board);

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case VK_UP:
		{
			Up_Arrow(players[0]);
			Update_Pos(players, board);

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case VK_OEM_PLUS:
		{
			int next_s = speed - 10;
			if (next_s > 10)
			{
				speed = next_s;
				SetTimer(hWnd, 1, speed, NULL);
			}
			else
			{
				speed = 100;
				SetTimer(hWnd, 1, speed, NULL);
			}
			break;
		}
		case VK_OEM_MINUS:
		{
			int next_s = speed + 100;
			if (next_s < 500)
			{
				speed = next_s;
				SetTimer(hWnd, 1, speed, NULL);
			}
			else
			{
				speed = 100;
				SetTimer(hWnd, 1, speed, NULL);
			}
			break;
		}
		}
		break;
	}

	case WM_LBUTTONDOWN:
	{
		if (players.empty()) break;

		mx = LOWORD(lParam);
		my = HIWORD(lParam);
		int cellX = mx / board.cellSize;
		int cellY = my / board.cellSize;
		if (board.status[cellY][cellX] == CLEAR) {
			players[0].pos_X = max(0, min(cellX, bSize - 1));
			players[0].pos_Y = max(0, min(cellY, bSize - 1));

			Update_Pos(players, board);
		}
		else if (board.status[cellY][cellX] == PLAYER) {
			players[0].shape = TRIANGLE;
		}
		

		// 기존 코드
		// InvalidateRect(hWnd, NULL, TRUE);
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_RBUTTONDOWN:
	{
		rx = LOWORD(lParam);
		ry = HIWORD(lParam);

		Init_Obstacle(board, obstacle[obsNum], rx, ry);
		if (obsNum + 1 < 20) { ++obsNum; }
		else { break; }

		// 기존 코드
		// InvalidateRect(hWnd, NULL, TRUE);
		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_TIMER:
	{
		if (start && !players.empty()) {
			switch (players[0].player_direct) {
			case UP:
			{
				Move_Up(players, board);
				break;
			}
			case DOWN:
			{
				Move_Down(players, board);
				break;
			}
			case RIGHT:
			{
				Move_Right(players, board);
				break;
			}
			case LEFT:
			{
				Move_Left(players, board);
				break;
			}
			}

			Check_Item(item, players, board);
			Eat_Item(item, players, board);
			Add_Tail(item, players);
			Update_Pos(players, board);

			// 기존 코드
			// InvalidateRect(hWnd, NULL, TRUE);
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		break;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		// ------------------------------------------------
		// 기존 버전: 화면에 직접 그리던 코드
		// 아래는 네 원래 WM_PAINT 내용을 주석 처리해둔 것
		// ------------------------------------------------
		/*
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
			HBRUSH hBrush = CreateSolidBrush(players[i].color);
			HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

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
			if (!item[i].attached) {
				HBRUSH hBrush = CreateSolidBrush(item[i].color);
				HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

				int cellLeft = board.start_x + item[i].pos_X * board.cellSize;
				int cellTop = board.start_y + item[i].pos_Y * board.cellSize;

				int centerX = cellLeft + board.cellSize / 2;
				int centerY = cellTop + board.cellSize / 2;

				int half = item[i].item_size / 2;

				int left = centerX - half;
				int top = centerY - half;
				int right = centerX + half;
				int bottom = centerY + half;

				Rectangle(hDC, left, top, right, bottom);

				SelectObject(hDC, oldBrush);
				DeleteObject(hBrush);
			}
		}

		// 4. 장애물 출력
		for (int i = 0; i < itemCnt; ++i)
		{
			HBRUSH obsBrush = CreateSolidBrush(obstacle[i].color);
			HBRUSH oldObsBrush = (HBRUSH)SelectObject(hDC, obsBrush);

			int cellLeft = board.start_x + obstacle[i].pos_X * board.cellSize;
			int cellTop = board.start_y + obstacle[i].pos_Y * board.cellSize;

			int centerX = cellLeft + board.cellSize / 2;
			int centerY = cellTop + board.cellSize / 2;

			int half = board.cellSize / 2;

			int left = centerX - half;
			int top = centerY - half;
			int right = centerX + half;
			int bottom = centerY + half;

			Rectangle(hDC, left, top, right, bottom);

			SelectObject(hDC, oldObsBrush);
			DeleteObject(obsBrush);
		}
		*/

		// ------------------------------------------------
		// 변경 버전: 더블버퍼링
		// 1) 메모리 DC에 먼저 그림
		// 2) 마지막에 한 번만 화면에 복사
		// ------------------------------------------------
		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(hDC, rt.right - rt.left, rt.bottom - rt.top);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		DrawGameScene(memDC, rt, board, players, item, obstacle);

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

	case WM_DESTROY: {
		KillTimer(hWnd, 1);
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