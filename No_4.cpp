#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <limits>

using namespace std;

enum STATUS
{
	OPEN,
	CLOSED,
	CORRECT,
};

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<int> uid(65, 122);

bool odd = false;
bool even = false;
bool first = true;

void Clear_Input()
{
	cin.clear();
	cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

class Board
{
	int axis_X;
	int axis_Y;
	int prev_X;
	int prev_Y;
	int oddX;
	int oddY;
	int cell;

	// pair로 두어서 좌표를 짝지어 넣음
	std::vector<std::pair<int, int>> pos;
	std::vector<vector<char>> board;
	std::vector<vector<STATUS>> check;
public:
	Board(int x, int y);
	void Set_Cell();
	void Draw_board();
	void Input_Key(char c);
	void Open_Cell(int x, int y);
};

Board::Board(int x, int y) :
	axis_X{ x }, axis_Y{ y },
	cell{ (x * y) / 2 }, prev_X{}, prev_Y{},
	oddX{}, oddY{} {}

void Board::Set_Cell()
{
	int allCell = axis_X * axis_Y;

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

	// i, j 를 짝지어서 pair형식의 vec에 넣음
	for (int i = 0; i < axis_Y; ++i) {
		for (int j = 0; j < axis_X; ++j) {
			pos.push_back({ i, j });
		}
	}

	// shuffle로 좌표를 섞음
	std::shuffle(pos.begin(), pos.end(), gen);

	board.assign(axis_Y, vector<char>(axis_X, '*'));
	check.assign(axis_Y, vector<STATUS>(axis_X, CLOSED));
	if (even)
	{
		for (int i = 0; i < cell / 2; ++i) {
			char alp = 'a' + i;

			// *2를 하는 이유는 중복을 피하기 위함
			int firstY = pos[i * 2].first;
			int firstX = pos[i * 2].second;

			int secondY = pos[i * 2 + 1].first;
			int secondX = pos[i * 2 + 1].second;

			board[firstY][firstX] = alp;
			board[secondY][secondX] = alp;
		}
	}
	else
	{
		int i = 0;
		for (i; i < cell / 2; ++i) {
			char alp = 'a' + i;

			// *2를 하는 이유는 중복을 피하기 위함
			int firstY = pos[i * 2].first;
			int firstX = pos[i * 2].second;

			int secondY = pos[i * 2 + 1].first;
			int secondX = pos[i * 2 + 1].second;

			board[firstY][firstX] = alp;
			board[secondY][secondX] = alp;
		}

		oddX = pos[i * 2].first;
		oddY = pos[i * 2].second;

		int jokerX = pos[i * 2 + 1].first;
		int jokerY = pos[i * 2 + 1].second;

		board[oddY][oddX] = 'a' + i;
		board[jokerY][jokerX] = '@';
	}
}

void Board::Draw_board()
{
	for (int i = 0; i < axis_X; ++i) {
		cout << " " << static_cast<char>('a' + i);
	}
	cout << endl;
	for (int i = 0; i < axis_Y; ++i) {
		cout << i + 1;
		for (int j = 0; j < axis_X; ++j) {
			if (check[i][j] == CLOSED)
			{
				cout << " " << '*';
			}
			else
			{
				cout << " " << board[i][j];
			}
		}

		cout << endl;
	}

}

void Board::Open_Cell(int x, int y)
{
	// 이미 열렸거나 정답 처리된 칸은 다시 선택X.
	if (check[y][x] != CLOSED)
	{
		return;
	}

	// 조커
	if (board[y][x] == '@')
	{
		check[y][x] = CORRECT;
		check[prev_Y][prev_X] = CLOSED;

		for (int i = 0; i < axis_Y; ++i) {
			for (int j = 0; j < axis_X; ++j) {
				if (board[i][j] == board[oddY][oddX])
				{
					check[i][j] = CORRECT;
				}
			}
		}
		return;
	}

	//처음
	if (first)
	{
		prev_X = x;
		prev_Y = y;
		check[y][x] = OPEN;
		first = false;
	}
	else
	{
		check[y][x] = OPEN;

		bool prevAlp = board[prev_Y][prev_X] != '*';
		bool curAlp = board[y][x] != '*';
		bool sameAlp = board[y][x] == board[prev_Y][prev_X];

		if (prevAlp && curAlp && sameAlp)
		{
			check[y][x] = CORRECT;
			check[prev_Y][prev_X] = CORRECT;

			board[y][x] = toupper(board[y][x]);
			board[prev_Y][prev_X] = toupper(board[prev_Y][prev_X]);

		}
		else
		{
			system("cls");
			Draw_board();

			std::this_thread::sleep_for(std::chrono::seconds(2));

			check[y][x] = CLOSED;
			check[prev_Y][prev_X] = CLOSED;
			system("cls");
		}
		first = true;
	}

}

void Board::Input_Key(char c)
{
	if (c == 'r')
	{
		Clear_Input();
		pos.clear();
		board.clear();
		first = true;
		Board::Set_Cell();
	}
	else if (c == 'h')
	{
		Clear_Input();
		system("cls");

		for (int i = 0; i < axis_Y; ++i) {
			for (int j = 0; j < axis_X; ++j) {
				if (board[i][j] != '*')
				{
					cout << " " << board[i][j];
				}
				else
				{
					cout << " " << '*';
				}
			}
			cout << endl;
		}

		cout.flush();
		// 현재 프로그램을 2초 동안 대기
		std::this_thread::sleep_for(std::chrono::seconds(2));

		system("cls");
	}
	else if (c == 'q')
	{
		Clear_Input();
		exit(0);
	}
	else if (c >= '0' && c <= '9')
	{
		int x = c - '0';
		int y{};

		if (!(cin >> y))
		{
			Clear_Input();
			cout << "잘못된 입력입니다." << endl;
			return;
		}

		Clear_Input();

		if (x < 1 || x > axis_X || y < 1 || y > axis_Y)
		{
			cout << "좌표가 범위를 벗어났습니다." << endl;
			return;
		}

		Board::Open_Cell(x - 1, y - 1);
	}
	else
	{
		Clear_Input();
		cout << "잘못된 입력입니다." << endl;
	}
}

int main()
{
	int x{};
	int y{};
	char cmd{};

	while (true) {
		cout << "가로와 세로를 입력해주세요" << endl << "x, y: ";


		if (!(cin >> x >> y))
		{
			Clear_Input();
			cout << "잘못된 입력입니다." << endl;
			continue;
		}

		Clear_Input();

		if (x < 3 || x > 6 || y < 3 || y > 6)
		{
			cout << "범위를 벗어났습니다. " << endl;
		}
		else
		{
			break;
		}
	}

	Board boards{ x, y };

	boards.Set_Cell();
	boards.Draw_board();

	while (true)
	{

		cout << "명령어를 입력하세요: ";

		if (!(cin >> cmd))
		{
			break;
		}
		boards.Input_Key(cmd);

		if (cmd != 'h')
		{
			boards.Draw_board();
		}
	}
}
