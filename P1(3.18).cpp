//1. 화면에 바둑판 그리기
// 19x19 크기의 바둑판 -> 반복문 2개 사용
//2.좌표입력
// cin 사용 -> x,y 좌표 입력해야 하니까 변수 2개
// 좌상귀 0,0 우하귀 18,18
// x,y의 범위는 0 < x,y < 18
//3. 이미 돌이 놓여있는 경우
// 돌 판정을 어떻게 할 것인가? -> 배열을 이용
// -> 19x19크기의 배열을 만들어 돌을 놓았을 때 1을 넣고 
// 새로운 좌표를 넣었을 때 그 값이 1 이면 판정
// 4. 검은돌과 흰돌을 번갈아 놓기
// bool 함수를 사용해서 true일때 흑돌 false일때 백돌
// 5. 돌의 개수 출력
// 검은돌일 때 흑돌 갯수 한개 추가, 백돌일때 백돌 개수 1개 추가


#include <iostream>

const int bSize = 19;


void printBoard(int board[][bSize], int x, int y, int& blackCnt, int& whiteCnt ,bool& turn) {
	system("cls");
	//돌 검사
	if (board[y][x] == 1) {
		std::cout << "이미 돌이 놓여있습니다. " << std::endl;
	}
	else {
		//좌표값 입력
		if (turn) {
			board[y][x] = 1;
			++blackCnt;
			turn = false;
		}
		else if (!turn) {
			board[y][x] = 2;
			++whiteCnt;
			turn = true;
		}
		//보드판 그리기
		for (int i = 0; i < bSize; ++i) {
			for (int j = 0; j < bSize; ++j) {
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
	}
}


int main() {



	int board[bSize][bSize];
	int boardX = 0, boardY = 0;
	int blackCnt = 0, whiteCnt = 0;
	bool flag = true;
	bool blackTurn = true;

	while (flag) {
		std::cout << "좌표를 입력해주세요: ";
		std::cin >> boardY >> boardX;

		if (std::cin.fail()) {
			std::cout << "잘못 입력하셨습니다, 다시 입력하세요" << std::endl;
			std::cin.clear();
			std::cin.ignore(1000, '\n');
		}
		else if (boardY < 0 || boardY > 18 || boardX < 0 || boardX > 18) {
			std::cout << "범위를 벗어났습니다. " << std::endl;
			std::cin.clear();
			std::cin.ignore(1000, '\n');
		}
		else {
			printBoard(board, boardX, boardY, blackCnt, whiteCnt,blackTurn);
			std::cout << "흑돌의 개수: " << blackCnt << std::endl;
			std::cout << "백돌의 개수: " << whiteCnt << std::endl;
		}

	}

}