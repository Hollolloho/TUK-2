#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <cctype>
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
	void Finish_Game();

};

Board::Board(int x, int y) :
	axis_X{ x }, axis_Y{ y },
	cell{ (x * y) / 2 }, prev_X{}, prev_Y{} {
}

void Board::Set_Cell()
{
	int allCell = axis_X * axis_Y;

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

	// 전체 칸 수의 절반만큼 서로 다른 알파벳 쌍을 배치.
	for (int i = 0; i < cell; ++i) {
		char alp = 'a' + i;

		int firstY = pos[i * 2].first;
		int firstX = pos[i * 2].second;

		int secondY = pos[i * 2 + 1].first;
		int secondX = pos[i * 2 + 1].second;

		board[firstY][firstX] = alp;
		board[secondY][secondX] = alp;
	}

	// 홀수 보드에서 마지막 남은 한 칸은 JOKER로 사용.
	if (allCell % 2 != 0)
	{
		int jokerIndex = cell * 2;
		int jokerY = pos[jokerIndex].first;
		int jokerX = pos[jokerIndex].second;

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
		bool sameAlp = board[y][x] == board[prev_Y][prev_X];
		bool hasJoker = board[y][x] == '@' || board[prev_Y][prev_X] == '@';

		if (hasJoker)
		{
			char targetAlp;

			if (board[y][x] == '@')
			{
				targetAlp = board[prev_Y][prev_X];
			}
			else
			{
				targetAlp = board[y][x];
			}

			// JOKER와 함께 선택한 알파벳의 두 카드를 모두 연다.
			check[y][x] = CORRECT;
			check[prev_Y][prev_X] = CORRECT;

			for (int i = 0; i < axis_Y; ++i) {
				for (int j = 0; j < axis_X; ++j) {
					if (board[i][j] == targetAlp)
					{
						check[i][j] = CORRECT;
						board[i][j] = static_cast<char>(
							toupper(static_cast<unsigned char>(board[i][j]))
						);
					}
				}
			}

			Finish_Game();
		}
		else if (sameAlp)
		{
			check[y][x] = CORRECT;
			check[prev_Y][prev_X] = CORRECT;

			board[y][x] = toupper(board[y][x]);
			board[prev_Y][prev_X] = toupper(board[prev_Y][prev_X]);

			Finish_Game();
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
				cout << " " << board[i][j];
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


void Board::Finish_Game()
{
	for (int i = 0; i < axis_Y; ++i) {
		for (int j = 0; j < axis_X; ++j) {
			int cnt = 0;
			if (check[i][j] == CORRECT)
			{
				++cnt;

				if (cnt >= cell)
				{
					cout << "모든 정답을 맞추셨습니다." << endl;
					exit(0);
				}
			}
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
