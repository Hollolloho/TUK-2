#include <iostream>

using namespace std;

const int bSize = 19;
const int dx = 1;
const int dy = 1;

// 보드 출력만 담당
void printBoard(int board[][bSize]) {

	for (int i = 0; i < bSize; ++i) {
		for (int j = 0; j < bSize; ++j) {
			if (board[i][j] == 1) {
				cout << "# ";
			}
			else if (board[i][j] == 2) {
				cout << "X ";
			}
			else if (board[i][j] == -1) {
				cout << "* ";
			}
			else if (board[i][j] == -2) {
				cout << "@ ";
			}
			else {
				cout << "+ ";
			}
		}
		cout << endl;
	}
}

// 좌표 범위 검사
bool checkRange(int x, int y) {
	if (x < 0 || x >= bSize || y < 0 || y >= bSize) {
		return false;
	}
	return true;
}

// 이미 돌이 있는지 검사
bool checkStone(int board[][bSize], int x, int y) {
	if (board[y][x] != 0) {
		return true;
	}
	return false;
}

// 돌 놓기 + 턴 변경
void placeStone(int board[][bSize], int x, int y, int& blackCnt, int& whiteCnt, bool& blackTurn) {
	if (blackTurn) {
		board[y][x] = 1;
		++blackCnt;
		blackTurn = false;
	}
	else {
		board[y][x] = 2;
		++whiteCnt;
		blackTurn = true;
	}
}

void CheckX(int board[][bSize]) {
	int board_black{};
	int board_white{};
	for (int i = 0; i < bSize; ++i) {
		board_black = 0;
		board_white = 0;
		for (int k = 0; k < bSize; ++k) {
			if (board[i][k] == 1) {
				++board_black;
			}
			else if(board[i][k] == 2){
				++board_white;
			}
		}
		cout << i << "번째 가로줄, 흑돌: " << board_black << " " << "백돌: " << board_white << endl; 
	}
}
void CheckY(int board[][bSize]) {
	int board_black{};
	int board_white{};
	for (int i = 0; i < bSize; ++i) {
		board_black = 0;
		board_white = 0;
		for (int k = 0; k < bSize; ++k) {
			if (board[k][i] == 1) {
				++board_black;
			}
			else if(board[k][i] == 2){
				++board_white;
			}
		}
		cout << i << "번째 세로줄, 흑돌: " << board_black << " " << "백돌: " << board_white << endl; 
	}
}

// 2번 문제
void ContiX(int board[][bSize]) {
	int conti_black{};
	int conti_white{};
	int save;
	for (int i = 0; i < bSize; ++i) {
		conti_black = 0;
		conti_white = 0;
		save = 1;
		for (int k = 0; k < bSize - 1; ++k) {
			if (board[i][k] != 0 && board[i][k] == board[i][k + 1]) {
				++save;
			}
			else if (board[i][k] == 1) {
				if (save > conti_black) conti_black = save;
				save = 1;
			}			
			else if (board[i][k] == 2) {
				if (save > conti_white) conti_white = save;
				save = 1;
			}
			else {
				if (board[i][k] == 1) {
					if (save > conti_black) conti_black = save;
					save = 1;
				}
				else if(board[i][k] == 2){
					if (save > conti_white) conti_white = save;
					save = 1;
				}
			}
		}
		if (conti_black > conti_white) {
			cout << i << "번째 가로줄, " << "흑돌: " << conti_black << endl;
		}
		else if(conti_white > conti_black){
			cout << i << "번째 가로줄, " << "백돌: " << conti_white << endl;
		}
		else { return; }
	}
}


void ContiY(int board[][bSize]) {
	int conti_black{};
	int conti_white{};
	int save;
	for (int i = 0; i < bSize; ++i) {
		conti_black = 0;
		conti_white = 0;
		save = 1;
		for (int k = 0; k < bSize - 1; ++k) {
			if (board[k][i] != 0 && board[k][i] == board[k+1][i]) {
				++save;
			}
			else if (board[k][i] == 1) {
				if (save > conti_black) conti_black = save;
				save = 1;
			}			
			else if (board[k][i] == 2) {
				if (save > conti_white) conti_white = save;
				save = 1;
			}
			else {
				if (board[k][i] == 1) {
					if (save > conti_black) conti_black = save;
					save = 1;
				}
				else if(board[k][i] == 2){
					if (save > conti_white) conti_white = save;
					save = 1;
				}
			}
		}
		if (conti_black > conti_white) {
			cout << i << "번째 세로줄, " << "흑돌: " << conti_black << endl;
		}
		else if(conti_white > conti_black){
			cout << i << "번째 세로줄, " << "백돌: " << conti_white << endl;
		}
		else { return; }
	}
}
// 3번 문제
void UpdateMax(int color, int count, int& black_max, int& white_max) {
	if (color == 1) {
		if (count > black_max) black_max = count;
	}
	else if (color == 2) {
		if (count > white_max) white_max = count;
	}
}

void ScanLine(int board[][bSize], int x, int y, int dx, int dy, int& black_max, int& white_max) {
	int color = 0;
	int count = 0;

	while (x >= 0 && x < bSize && y >= 0 && y < bSize) {
		if (board[y][x] == 0) {
			UpdateMax(color, count, black_max, white_max);
			color = 0;
			count = 0;
		}
		else if (board[y][x] == color) {
			++count;
		}
		else {
			UpdateMax(color, count, black_max, white_max);
			color = board[y][x];
			count = 1;
		}

		x += dx;
		y += dy;
	}

	UpdateMax(color, count, black_max, white_max);
}

int CrossDown(int board[][bSize]) {
	int black_max = 0;
	int white_max = 0;

	// 윗줄 시작점
	for (int sx = 0; sx < bSize; ++sx) {
		ScanLine(board, sx, 0, 1, 1, black_max, white_max);
	}

	// 왼쪽줄 시작점 (0,0 제외)
	for (int sy = 1; sy < bSize; ++sy) {
		ScanLine(board, 0, sy, 1, 1, black_max, white_max);
	}

	cout << "대각선(\\) 흑 최대 연속: " << black_max << '\n';
	cout << "대각선(\\) 백 최대 연속: " << white_max << '\n';

	return (black_max > white_max) ? black_max : white_max;
}

int CrossUp(int board[][bSize]) {
	int black_max = 0;
	int white_max = 0;

	// 아랫줄 시작점
	for (int sx = 0; sx < bSize; ++sx) {
		ScanLine(board, sx, bSize - 1, 1, -1, black_max, white_max);
	}

	// 왼쪽줄 시작점 (0, bSize - 1 제외)
	for (int sy = bSize - 2; sy >= 0; --sy) {
		ScanLine(board, 0, sy, 1, -1, black_max, white_max);
	}

	cout << "역대각선(/) 흑 최대 연속: " << black_max << '\n';
	cout << "역대각선(/) 백 최대 연속: " << white_max << '\n';

	return (black_max > white_max) ? black_max : white_max;
}

// 4번 문제
void ResetStone(int board[][bSize]) {
	for (int i = 0; i < bSize; ++i) {
		for (int k = 0; k < bSize; ++k) {
			if (board[i][k] == -1) board[i][k] = 1;
			else if (board[i][k] == -2) board[i][k] = 2;
		}
	}
}

void ChangeStone(int board[][bSize]) {
	ResetStone(board);

	for (int i = 0; i < bSize; ++i) {
		int save = 1;

		int blackCount = 0;
		int whiteCount = 0;

		int blackStart = -1;
		int whiteStart = -1;

		for (int k = 0; k < bSize - 1; ++k) {
			if (board[i][k] != 0 && board[i][k] == board[i][k + 1]) {
				++save;
			}
			else {
				// 현재 연속이 끝나는 시점
				if (board[i][k] == 1) {
					if (save > blackCount) {
						blackCount = save;
						blackStart = k - save + 1;
					}
				}
				else if (board[i][k] == 2) {
					if (save > whiteCount) {
						whiteCount = save;
						whiteStart = k - save + 1;
					}
				}

				save = 1;
			}
		}

		// 마지막 칸까지 이어진 연속 처리
		if (board[i][bSize - 1] == 1) {
			if (save > blackCount) {
				blackCount = save;
				blackStart = bSize - save;
			}
		}
		else if (board[i][bSize - 1] == 2) {
			if (save > whiteCount) {
				whiteCount = save;
				whiteStart = bSize - save;
			}
		}

		// 더 긴 쪽 하나만 표시
		if (blackCount > whiteCount && blackStart != -1) {
			for (int j = 0; j < blackCount; ++j) {
				board[i][blackStart + j] = -1;
			}
		}
		else if (whiteCount > blackCount && whiteStart != -1) {
			for (int j = 0; j < whiteCount; ++j) {
				board[i][whiteStart + j] = -2;
			}
		}
		// 동률이면 아무 것도 표시 안 함
	}
}

// 입력 버퍼 정리
void clearBuffer() {
	cin.clear();
	cin.ignore(1000, '\n');
}

int main() {
	int board[bSize][bSize]{};   // 전부 0으로 초기화
	int boardX = 0;
	int boardY = 0;
	int blackCnt = 0;
	int whiteCnt = 0;
	bool flag = true;
	bool blackTurn = true;

	while (flag) {
		cout << "좌표를 입력해주세요: ";
		cin >> boardY >> boardX;
		
		if (cin.fail()) {
			cout << "잘못 입력하셨습니다. 다시 입력하세요." << endl;
			clearBuffer();
			continue;
		}
		ResetStone(board);   // 이전 표시 복구
		if (!checkRange(boardX, boardY)) {
			cout << "범위를 벗어났습니다." << endl;
			clearBuffer();
			continue;
		}

		if (checkStone(board, boardX, boardY)) {
			cout << "이미 돌이 놓여있습니다." << endl;
			continue;
		}

		
		placeStone(board, boardX, boardY, blackCnt, whiteCnt, blackTurn);

		cout << "1번 문제 " << endl;
		CheckX(board);
		CheckY(board);

		cout << '\n' << "2번 문제" << endl;
		ContiX(board);
		ContiY(board);

		cout << '\n' << "3번 문제" << endl;
		CrossDown(board);
		CrossUp(board);

		ChangeStone(board);  // 마지막에 표시용으로만 변경
		printBoard(board);

		cout << "흑돌의 개수: " << blackCnt << endl;
		cout << "백돌의 개수: " << whiteCnt << endl;
	}

	return 0;
}