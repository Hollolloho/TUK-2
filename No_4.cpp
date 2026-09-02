#include <iostream>
#include <vector>
#include <random>

using namespace std;

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> uid(65, 122);

bool odd = false;
bool even = false;

enum STATUS
{
	EMPTY,
	JOKER,
	MUNJA
};

class Board
{
	int axis_X;
	int axis_Y;
	int cell;
	std::uniform_int_distribution<int> uix;
	std::uniform_int_distribution<int> uiy;
	std::vector<vector<int>> vec;

public:
	Board(int x, int y);
	void Set_Cell();
	void Make_board();
};

Board::Board(int x, int y): 
	axis_X{x},axis_Y{y},
	cell{(x * y) / 2},
	uix(0, x - 1),uiy(0, y - 1){}

void Board::Set_Cell()
{
	int allCell = axis_X + axis_Y;
	int x, y{};
	for (int i = 0; i < cell; ++i) {
		x = uix(gen);
		y = uiy(gen);
	}

	if (allCell % 2 == 0)
	{
		even = true;
		odd = false;
	}
	else
	{
		odd = true;
		even = false;
	}
}

void Board::Make_board()
{
	if (odd == true) // 홀수
	{

	}
	else if (even == true) // 짝수
	{
		for (int i = 0; i < axis_Y; ++i) {
			for (int j = 0; j < axis_X; ++j) {
				cout << "* ";
			}
			cout << endl;
		}
	}
}

void Input_Key(char c)
{
	switch (c)
	{
	case 'r':	// 리셋
	{
		
	}
	case 'h':	// 힌트
	{

	}
	case 'q':	// 종료
	{
		exit(0);
	}
	}
}

int main()
{
	int x{};
	int y{};
	char cmd{};

	while (true) {
		cout << "가로와 세로를 입력해주세요" << endl << "x, y: ";


		cin >> x >> y;

		if (x < 3 || x > 6 || y < 3 || y > 6)
		{
			cout << "범위를 벗어났습니다. " << endl;
		}
		else
		{
			break;
		}
	}

	Board board{x, y};

	board.Set_Cell();
	board.Make_board();

	while (true)
	{
		cout << "명령어를 입력하세요: ";
		cin >> cmd;

		Input_Key(cmd);

	}
}
