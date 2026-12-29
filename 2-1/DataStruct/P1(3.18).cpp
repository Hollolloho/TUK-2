//1 바둑판 그리기
// 반복문 이용해서 바둑판 그리기

// 2  좌표를 입력받아 바둑판에 돌을 놓는 프로그램 작성
//(좌상귀(0,0), 우하귀 ( 18, 18 )

// 2-1 좌표를 입력받기 -> 변수 2개 생성. x,y
// 2-2 배열에 위치를 입력 -> 입력받은 위치는 위치 배열에 1을 대입 -> 돌 위치 확인용
// 2-2-1 배열 생성

#include <iostream>

const int size = 19;

int main() {

	int board[size][size]{};
	int boardX{};
	int boardY{};
	int blackCnt{};
	int whiteCnt{};
	bool flag = true;
	bool blackTurn = true;

	while (flag) {
		if (blackTurn) {
			std::cout << "검은돌의 좌표를 입력하세요: ";
			std::cin >> boardX >> boardY;
			if (0 > boardX || boardX > 20 || 0 > boardY || boardY > 20) {
				std::cout << "범위를 벗어났습니다." << std::endl;
				std::cin.clear();
				std::cin.ignore(1000, '\n');
				continue;
			}
		}
		else if (!blackTurn) {
			std::cout << "흰 돌의 좌표를 입력하세요: ";
			std::cin >> boardX >> boardY;
			if (0 > boardX || boardX > 20 || 0 > boardY || boardY > 20) {
				std::cout << "범위를 벗어났습니다." << std::endl;
				std::cin.clear();
				std::cin.ignore(1000, '\n');
				continue;
			}
		}
		if (std::cin.fail()) {
			std::cout << "숫자를 입력해주세요: " << std::endl;
			std::cin.clear();
			std::cin.ignore(1000, '\n');
		}
		else {
			if (board[boardX - 1][boardY - 1] == 1) {
				std::cout << "이미 돌이 놓여 있습니다." << std::endl;
				continue;
			}
			else if (board[boardX - 1][boardY - 1] == 2) {
				std::cout << "이미 돌이 놓여 있습니다." << std::endl;
				continue;
			}
			else {
				for (int i = 0; i < 19; ++i) {
					for (int j = 0; j < 19; ++j) {
						if (blackTurn) {
							if (boardX == j + 1 && boardY == i + 1) {
								board[i][j] = 1;
								++blackCnt;
								blackTurn = false;
							}
						}
						else if (!blackTurn) {
							if (boardX == j + 1 && boardY == i + 1) {
								board[i][j] = 2;
								++whiteCnt;
								blackTurn = true;
							}
						}
						if (board[i][j] == 1) {
							std::cout << "# ";
						}
						else if (board[i][j] == 2) {
							std::cout << "X ";
						}
						else {
							std::cout << "+ ";
						}
					}
					std::cout << std::endl;
				}
				std::cout << "검은돌의 갯수: " << blackCnt << std::endl;
				std::cout << "흰 돌의 갯수: " << whiteCnt << std::endl;
			}
		}
	}
}