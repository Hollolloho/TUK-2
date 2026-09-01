#include <iostream>
#include <random>

using namespace std;

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> uid(65, 122);

bool check = true;
bool odd = false;
bool even = false;

class Board
{
	int axis_X;
	int axis_Y;
	int cell;
public:
	void Set_Num(int x, int y)
	{
		if (x < 3 || x > 6 || y < 3 || y > 6)
		{
			cout << "범위를 벗어났습니다. " << endl;
		}
		else
		{
			x = axis_X;
			y = axis_Y;
			cell = (axis_X * axis_Y) / 2;
			check = false;
		}
	}

	void Set_Cell()
	{
		int allCell = cell * 2;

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
	void Make_board()
	{
		if (odd == true) // 홀수
		{

		}
		else if (even == false) // 짝수
		{
			for (int i = 0; i < axis_Y; ++i) {
				for (int j = 0; j < axis_X; ++i) {
					cout << "* ";
				}
				cout << endl;
			}
		}
	}
};



int main()
{
	Board board{};
	int x{};
	int y{};

	while (check) {
		cout << "가로와 세로를 입력해주세요" << endl << "x, y: ";


		cin >> x >> y;

		board.Set_Num(x, y);
	}

	board.Set_Cell();
	board.Make_board();
}