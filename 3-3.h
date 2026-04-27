#pragma once
#include <windows.h>
#include <vector>
#include <random>

const int bSize = 40;
const int itemCnt = 20;
const int max_row = 40;
const int max_col = 40;
const int jumpHeight = 2;

enum Board_Status {
	CLEAR,  // 빈칸
	PLAYER, // 주인공 칸
	ITEM,   // 아이템
	TAIL,   // 꼬리
	OBSTACLE    // 장애물
};

enum Player_Shape {
	CIRCLE,
	TRIANGLE
};

enum Player_status {
	SEPARATE_TAIL,  // 꼬리가 분리된 상태
	ADD_TAIL    // 꼬리와 합쳐진 상태
};

enum Direct {   // 방향
	RIGHT,
	UP,
	LEFT,
	DOWN,
	RECTANGLE,
	PAUSE,
	ITEMSIZE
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
	Player_Shape shape;

	bool isJumping = false;   // 점프 중인지
	bool jumpUp = true;       // 상승 중인지, 하강 중인지
	int jumpCount = 0;        // 현재 점프 단계
};

struct Item {
	int pos_X;
	int pos_Y;
	int move_num;  // 1번부터 5번까지 어떤 방식을 따를지
	int item_size;

	COLORREF color;
	Direct move;

	bool grow = false;
	bool active = false;  // 부딫히면 true로 바꿈
	bool attached = false;	// 합쳐지면 true로 바꿈
};

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

COLORREF MakeRandomColor();

void Player_Set(Player& p, const Board& b);
void Item_Set(Item& it, const Player& p, const Board& b);

void Init_cells(Board& b, const Player& p, const Item& it);
void Init_Board(Board& b, const std::vector<Player>& players, const Item item[]);

void Item_Left(Item& it, const Board& b);
void Item_Right(Item& it, const Board& b);
void Item_Up(Item& it, const Board& b);
void Item_Down(Item& it, const Board& b);

void Check_Item(Item it[], std::vector<Player>& p, Board& b);
void Eat_Item(Item it[], std::vector<Player>& p, const Board& b);

void Set_Tail(std::vector<Player>& p);
void Add_Tail(Item it[], std::vector<Player>& p);

void Update_Pos(std::vector<Player>& p, const Board& b);
void Follow_Body(std::vector<Player>& p, const std::vector<int>& oldX, const std::vector<int>& oldY);
void Player_Jump(std::vector<Player>& p, const Board& b);
void Move_Up(std::vector<Player>& p, const Board& b);
void Move_Right(std::vector<Player>& p, const Board& b);
void Move_Down(std::vector<Player>& p, const Board& b);
void Move_Left(std::vector<Player>& p, const Board& b);

void Right_Arrow(Player& p);
void Up_Arrow(Player& p);
void Left_Arrow(Player& p);
void Down_Arrow(Player& p);