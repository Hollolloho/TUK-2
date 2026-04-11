#include <windows.h>
#include <random>


HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Practice 2-12";

std::random_device rd;
std::mt19937 gen(rd());

// 랜덤 색상용
std::uniform_int_distribution<int> ucd(0, 255);
std::uniform_int_distribution<int> uShape(0, 3);

const int maxRow = 40;
const int maxCol = 40;
const int margin = 20;
const int padding = 4;

enum CellType {
	EMPTY,
	OBSTACLE,
	CHANGECOLOR,
	DOWNSIZE,
	UPSIZE,
	CHANGESHAPE,
	TARGETCELL
};

enum ShapeType {
	TRIANGLE,
	RECTANGLE_SHAPE,
	CIRCLE,
	ELLIPSE_SHAPE
};

struct Cell {
	CellType type{ EMPTY };
	COLORREF color{ RGB(255, 255, 255) };
	int value{ 0 };           // 확대/축소 단계 같은 값 저장용
	bool passable{ true };    // 통과 가능한지 여부
};

struct Board {
	int rows{ maxRow };
	int cols{ maxCol };
	int cellSize{};
	int startX{};
	int startY{};
	int endX{};
	int endY{};
	Cell cells[maxRow][maxCol]{};
};

struct Stone {
	int row{};           // 보드 상의 행 위치
	int col{};           // 보드 상의 열 위치
	int centerX{};       // 실제 화면상 중심 X
	int centerY{};       // 실제 화면상 중심 Y
	int size{};          // 돌의 전체 크기
	COLORREF color{};    // 돌 색
	ShapeType shape{};   // 돌 모양
};

COLORREF makeRandomColor() {
	return RGB(ucd(gen), ucd(gen), ucd(gen));
}

ShapeType MakeRandomShape() {
	return static_cast<ShapeType>(uShape(gen));
}


int MakeRandomSize(int cellSize, int padding) {
	int maxSize = cellSize - padding * 2;

	if (maxSize < 15) {
		maxSize = 15;
	}

	std::uniform_int_distribution<int> uSize(15, maxSize);
	return uSize(gen);
}


void MakeRandomPos(Board& b, int& row, int& col) {

	std::uniform_int_distribution uin(0, 39);   // 가로 세로 공통사용
	bool flag = true;
	int x = uin(gen);
	int y = uin(gen);
	while (flag) {
		if (b.cells[y][x].type == EMPTY) {
			row = y;
			col = x;
			b.cells[y][x].type = OBSTACLE;
			flag = false;
		}
		else {
			x = uin(gen);
			y = uin(gen);
		}
	}
}


void InitBoard(Board& board, const RECT& rect) {
	int usableW = (rect.right - rect.left) - margin * 2;
	int usableH = (rect.bottom - rect.top) - margin * 2;

	board.cellSize = min(usableW / board.cols, usableH / board.rows);
	board.startX = rect.left + margin;
	board.startY = rect.top + margin;
	board.endX = board.startX + board.cellSize * board.cols;
	board.endY = board.startY + board.cellSize * board.rows;
}

void InitCells(Board& board) {
	for (int r = 0; r < board.rows; ++r) {
		for (int c = 0; c < board.cols; ++c) {
			board.cells[r][c].type = EMPTY;
			board.cells[r][c].color = RGB(255, 255, 255);
			board.cells[r][c].value = 0;
			board.cells[r][c].passable = true;
		}
	}
}


void MarkTargetCell(Board& board, int row, int col) {
	board.cells[row][col].type = TARGETCELL;
	board.cells[row][col].color = RGB(255, 220, 255);
	board.cells[row][col].passable = true;
}

void UpdateStoneCenter(Stone& s, const Board& board) {
	s.centerX = board.startX + s.col * board.cellSize + board.cellSize / 2;
	s.centerY = board.startY + s.row * board.cellSize + board.cellSize / 2;
}

void InitStone(Stone& s, int row, int col, const Board& board) {
	s.row = row;
	s.col = col;
	s.shape = MakeRandomShape();
	s.color = RGB(255, 0, 0);
	s.size = board.cellSize;
	UpdateStoneCenter(s, board);
}

void InitGoalStone(Stone& s, int row, int col, Board& board) {
	s.row = row;
	s.col = col;
	s.shape = MakeRandomShape();
	s.color = RGB(255,0,0);
	s.size = board.cellSize;
	board.cells[row][col].type = TARGETCELL;
	UpdateStoneCenter(s, board);
}

void InitObstacleStone(Stone& s, int row, int col, Board& b) {
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	s.color = RGB(255, 0, 0);
	s.size = b.cellSize;
	b.cells[row][col].type = OBSTACLE;
	UpdateStoneCenter(s, b);
}

// 색상 변경
void InitColorStone(Stone& s, int row, int col, Board& b) {
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	s.color = makeRandomColor();
	s.size = b.cellSize;
	b.cells[row][col].type = CHANGECOLOR;
	UpdateStoneCenter(s, b);
}



// 사이즈 축소
void InitDownStone(Stone& s, int row, int col, Board& b, int num) {
	COLORREF makeColor[3]{ RGB(0,0,255), RGB(95, 0, 255), RGB(255,0,221) };	// 파란색은 10%축소, 보라색은 20% 축소, 핑크색은 30% 축소
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	if (num >= 3) {
		num = 2;
	}
	s.color = makeColor[num];
	s.size = b.cellSize;
	b.cells[row][col].type = DOWNSIZE;
	UpdateStoneCenter(s, b);
}
//확대
void InitUpStone(Stone& s, int row, int col, Board& b, int num) {
	COLORREF makeColor[3]{ RGB(255,94,0), RGB(134, 229, 127), RGB(92,209,229) };	// 주황색 10% 확대, 연두색 20% 확대, 하늘색 30%확대
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	if (num >= 3) {
		num = 2;
	}
	s.color = makeColor[num];
	s.size = b.cellSize;
	b.cells[row][col].type = UPSIZE;
	UpdateStoneCenter(s, b);
}
// 모양 변경
void InitShapeStone(Stone& s, int row, int col, Board& b) {
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	s.color = RGB(3, 0, 102);	// 네이비
	s.size = b.cellSize;
	b.cells[row][col].type = CHANGESHAPE;
	UpdateStoneCenter(s, b);
}


void DrawCells(HDC hDC, const Board& board) {
	for (int r = 0; r < board.rows; ++r) {
		for (int c = 0; c < board.cols; ++c) {
			if (board.cells[r][c].type == EMPTY) {
				continue;
			}

			int x1 = board.startX + c * board.cellSize;
			int y1 = board.startY + r * board.cellSize;
			int x2 = x1 + board.cellSize;
			int y2 = y1 + board.cellSize;

			HBRUSH hBrush = CreateSolidBrush(board.cells[r][c].color);
			HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

			Rectangle(hDC, x1, y1, x2, y2);

			SelectObject(hDC, oldBrush);
			DeleteObject(hBrush);
		}
	}
}

void DrawBoard(HDC hDC, const Board& board) {
	Rectangle(hDC, board.startX, board.startY, board.endX, board.endY);

	for (int i = 1; i < board.rows; ++i) {
		int y = board.startY + i * board.cellSize;
		MoveToEx(hDC, board.startX, y, NULL);
		LineTo(hDC, board.endX, y);
	}

	for (int k = 1; k < board.cols; ++k) {
		int x = board.startX + k * board.cellSize;
		MoveToEx(hDC, x, board.startY, NULL);
		LineTo(hDC, x, board.endY);
	}
}

void DrawStone(HDC hDC, const Stone& s) {
	HBRUSH hBrush = CreateSolidBrush(s.color);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

	int half = s.size / 2;

	switch (s.shape) {
	case CIRCLE:
		Ellipse(hDC,
			s.centerX - half, s.centerY - half,
			s.centerX + half, s.centerY + half);
		break;

	case RECTANGLE_SHAPE:
		Rectangle(hDC,
			s.centerX - half, s.centerY - half,
			s.centerX + half, s.centerY + half);
		break;

	case TRIANGLE: {
		POINT pt[3]{};
		pt[0] = { s.centerX,        s.centerY - half }; // 위 꼭짓점
		pt[1] = { s.centerX - half, s.centerY + half }; // 왼쪽 아래
		pt[2] = { s.centerX + half, s.centerY + half }; // 오른쪽 아래
		Polygon(hDC, pt, 3);
		break;
	}

	case ELLIPSE_SHAPE:
		Ellipse(hDC,
			s.centerX - half, s.centerY - half / 2,
			s.centerX + half, s.centerY + half / 2);
		break;
	}

	SelectObject(hDC, oldBrush);
	DeleteObject(hBrush);
}

//기능 구현
// 칸 체크
bool checkCell(const Board& b, int row, int col, CellType type) {	// Board를 const로 읽기
	// const &로 읽지 않으면 매 시행시 25600 바이트를 넘겨 스택 오버플로우가 일어남.
	if (row < 0 || row >= b.rows || col < 0 || col >= b.cols) {
		return false;
	}

	if (b.cells[row][col].type == type) {
		return true;
	}

	else {
		return false;
	}
}

// 색상 변경 칸
// 다음 위치에 도달할 셀이 CHANGECOLOR인지

void change(Stone& s) {
	s.color = makeRandomColor();
}

// 크기 변경 칸 ver 축소
void TosizeDown(Stone& s, const Stone target[], int row, int col, int num) {
	if (s.row == target[num].row && s.col == target[num].col) {
		if (target[num].color == RGB(0, 0, 255)) {
			s.size = s.size * 0.9;
		}
		else if (target[num].color == RGB(95, 0, 255)) {
			s.size = s.size * 0.8;
		}
		else if (target[num].color == RGB(255, 0, 221)) {
			s.size = s.size * 0.7;
		}
	}
}

// 크키 변경 칸 ver 확대
void TosizeUp(Stone& s, const Stone target[], int row, int col, int num) {
	if (s.row == target[num].row && s.col == target[num].col) {
		if (target[num].color == RGB(255, 94, 0)) {
			s.size = s.size * 1.1;
		}
		else if (target[num].color == RGB(134, 229, 127)) {
			s.size = s.size * 1.2;
		}
		else if (target[num].color == RGB(92, 209, 229)) {
			s.size = s.size * 1.3;
		}
	}
}

// 모양변경칸
void TochangeShape(Stone& s) {
	s.shape = MakeRandomShape();
}

// 목표 도달시
bool checkGoal(const Stone& stone, const Stone& target, const Board& board) {
	if (stone.size == target.size &&
		stone.color == target.color && 
		stone.shape == target.shape) 
	{
		return true;
	}
	else return false;
}
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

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
		0, 0, 800, 800,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	RECT rect;
	static Board board{};

	// 0번 돌 = 좌상단 시작
	// 1번 돌 = 우상단 시작
	static Stone stone[2]{};

	//원래 모양 저장용
	static Stone save[2]{};
	for (int i = 0; i < 2; ++i) {
		save[i] = stone[i];
	}
	
	// 여기부터는 특수칸
	static Stone obstacle[4];
	static Stone changeColor[4];
	static Stone sizeDown[4];
	static Stone sizeUp[4];
	static Stone changeShape[4];

	// 목표 돌
	static Stone goal{};
	static bool firstReachGoal = false; // 첫번째 돌이목표 지점에 도달했는지
	static bool secondReachGoal = false; // 두번째 돌이 목표지점에 도달했는지
	// 턴 정보
	static bool firstturn = true;
	static bool secondturn = false;
	static int firstTurnCnt{};
	static int secondTurnCnt{};

	switch (msg) {
	case WM_CREATE: {
		GetClientRect(hWnd, &rect);

		// 보드 크기 및 시작/끝 좌표 계산
		InitBoard(board, rect);

		// 모든 칸 초기화
		InitCells(board);

		// 첫 번째 돌: 좌상단 (row=0, col=0)
		InitStone(stone[0], 0, 0, board);

		// 두 번째 돌: 우상단 (row=0, col=maxCol-1)
		InitStone(stone[1], 0, maxCol - 1, board);

		// 목표 돌: 하단 중앙
		InitGoalStone(goal, maxRow - 1, maxCol / 2, board);

		// 장애물
		for (int i = 0; i < 4; ++i) {
			MakeRandomPos(board, obstacle[i].row, obstacle[i].col);
			MakeRandomPos(board, changeColor[i].row, changeColor[i].col);
			MakeRandomPos(board, sizeDown[i].row, sizeDown[i].col);
			MakeRandomPos(board, sizeUp[i].row, sizeUp[i].col);
			MakeRandomPos(board, changeShape[i].row, changeShape[i].col);

			InitObstacleStone(obstacle[i], obstacle[i].row, obstacle[i].col, board);
			InitColorStone(changeColor[i], changeColor[i].row, changeColor[i].col, board);
			InitDownStone(sizeDown[i], sizeDown[i].row, sizeDown[i].col, board, i);
			InitUpStone(sizeUp[i], sizeUp[i].row, sizeUp[i].col, board, i);
			InitShapeStone(changeShape[i], changeShape[i].row, changeShape[i].col, board);
		}

		// 목표 칸 표시
		MarkTargetCell(board, maxRow - 1, maxCol / 2);

		break;
	}

	case WM_KEYDOWN:
	{
		int key = tolower((unsigned char)wParam);

		switch (key) {
			//r,q구현
		case 'r': {
			GetClientRect(hWnd, &rect);

			//출력된 화면 지우기

			// 보드 크기 및 시작/끝 좌표 계산
			InitBoard(board, rect);

			// 모든 칸 초기화
			InitCells(board);

			// 첫 번째 돌: 좌상단 (row=0, col=0)
			InitStone(stone[0], 0, 0, board);

			// 두 번째 돌: 우상단 (row=0, col=maxCol-1)
			InitStone(stone[1], 0, maxCol - 1, board);

			// 목표 돌: 하단 중앙
			InitStone(goal, maxRow - 1, maxCol / 2, board);

			// 장애물
			for (int i = 0; i < 4; ++i) {
				MakeRandomPos(board, obstacle[i].row, obstacle[i].col);
				MakeRandomPos(board, changeColor[i].row, changeColor[i].col);
				MakeRandomPos(board, sizeDown[i].row, sizeDown[i].col);
				MakeRandomPos(board, sizeUp[i].row, sizeUp[i].col);
				MakeRandomPos(board, changeShape[i].row, changeShape[i].col);

				InitObstacleStone(obstacle[i], obstacle[i].row, obstacle[i].col, board);
				InitColorStone(changeColor[i], changeColor[i].row, changeColor[i].col, board);
				InitDownStone(sizeDown[i], sizeDown[i].row, sizeDown[i].col, board, i);
				InitUpStone(sizeUp[i], sizeUp[i].row, sizeUp[i].col, board, i);
				InitShapeStone(changeShape[i], changeShape[i].row, changeShape[i].col, board);
			}
			if (!firstturn) {
				firstturn = true;
			}
			firstReachGoal = false;
			secondReachGoal = false;
			// 목표 칸 표시
			MarkTargetCell(board, maxRow - 1, maxCol / 2);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case 'q':
		{
			PostQuitMessage(0);
			HideCaret(hWnd);
			break;
		}
		}

		if (firstturn) {   // player 1 차례
			switch (key) {
			case 'w':
				if (stone[0].row > 0) {
					if (checkCell(board, stone[0].row - 1, stone[0].col, OBSTACLE)) {
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						--stone[0].row;
						if (firstTurnCnt == 30) {
							stone[0].shape = save[0].shape;
						}
						if (checkCell(board, stone[0].row, stone[0].col, CHANGECOLOR)) {
							change(stone[0]);
						}
						if (checkCell(board, stone[0].row, stone[0].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[0], sizeDown, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[0], sizeUp, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, CHANGESHAPE)) {
							if (firstTurnCnt != 0) {
								firstTurnCnt = 0;
								save[0].shape = stone[0].shape;
								TochangeShape(stone[0]);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, TARGETCELL)) {
							if (checkGoal(stone[0], goal, board)) {
								firstReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[0], board);
						++firstTurnCnt;
						firstturn = false;
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}

				}
				break;

			case 'a':
				if (stone[0].col > 0) {
					if (checkCell(board, stone[0].row, stone[0].col - 1, OBSTACLE)) {
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (firstTurnCnt == 30) {
							stone[0].shape = save[0].shape;
						}

						--stone[0].col;
						if (checkCell(board, stone[0].row, stone[0].col, CHANGECOLOR)) {
							change(stone[0]);
						}
						if (checkCell(board, stone[0].row, stone[0].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[0], sizeDown, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[0], sizeUp, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, CHANGESHAPE)) {
							if (firstTurnCnt != 0) {
								firstTurnCnt = 0;
								save[0].shape = stone[0].shape;
								TochangeShape(stone[0]);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, TARGETCELL)) {
							if (checkGoal(stone[0], goal, board)) {
								firstReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[0], board);
						++firstTurnCnt;
						firstturn = false;
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;

			case 's':
				if (stone[0].row < maxRow - 1) {

					if (checkCell(board, stone[0].row + 1, stone[0].col, OBSTACLE)) {
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (firstTurnCnt == 30) {
							stone[0].shape = save[0].shape;
						}
						++stone[0].row;
						if (checkCell(board, stone[0].row, stone[0].col, CHANGECOLOR)) {
							change(stone[0]);
						}
						if (checkCell(board, stone[0].row, stone[0].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[0], sizeDown, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[0], sizeUp, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, CHANGESHAPE)) {
							if (firstTurnCnt != 0) {
								firstTurnCnt = 0;
								save[0].shape = stone[0].shape;
								TochangeShape(stone[0]);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, TARGETCELL)) {
							if (checkGoal(stone[0], goal, board)) {
								firstReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[0], board);
						++firstTurnCnt;
						firstturn = false;
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'd':
				if (stone[0].col < maxCol - 1) {
					if (checkCell(board, stone[0].row, stone[0].col + 1, OBSTACLE)) {
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (firstTurnCnt == 30) {
							stone[0].shape = save[0].shape;
						}
						++stone[0].col;
						if (checkCell(board, stone[0].row, stone[0].col, CHANGECOLOR)) {
							change(stone[0]);
						}
						if (checkCell(board, stone[0].row, stone[0].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[0], sizeDown, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[0], sizeUp, stone[0].row, stone[0].col, i);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, CHANGESHAPE)) {
							if (firstTurnCnt != 0) {
								firstTurnCnt = 0;
								save[0].shape = stone[0].shape;
								TochangeShape(stone[0]);
							}
						}
						if (checkCell(board, stone[0].row, stone[0].col, TARGETCELL)) {
							if (checkGoal(stone[0], goal, board)) {
								firstReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[0], board);
						++firstTurnCnt;
						firstturn = false;
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;
			}
			break;
		}
		else if (secondturn) {   // player 2 차례
			switch (key) {
			case 'i':
				if (stone[1].row > 0) {
					if (checkCell(board, stone[1].row - 1, stone[1].col, OBSTACLE)) {
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (secondTurnCnt == 30) {
							stone[1].shape = save[1].shape;
						}
						--stone[1].row;
						if (checkCell(board, stone[1].row, stone[1].col, CHANGECOLOR)) {
							change(stone[1]);
						}
						if (checkCell(board, stone[1].row, stone[1].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[1], sizeDown, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[1], sizeUp, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, CHANGESHAPE)) {
							if (secondTurnCnt != 0) {
								secondTurnCnt = 0;
								save[1].shape = stone[1].shape;
								TochangeShape(stone[1]);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, TARGETCELL)) {
							if (checkGoal(stone[1], goal, board)) {
								secondReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[1], board);
						++secondTurnCnt;
						secondturn = false;
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;

			case 'j':
				if (stone[1].col > 0) {
					if (checkCell(board, stone[1].row, stone[1].col - 1, OBSTACLE)) {
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (secondTurnCnt == 30) {
							stone[1].shape = save[1].shape;
						}
						--stone[1].col;
						if (checkCell(board, stone[1].row, stone[1].col, CHANGECOLOR)) {
							change(stone[1]);
						}
						if (checkCell(board, stone[1].row, stone[1].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[1], sizeDown, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[1], sizeUp, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, CHANGESHAPE)) {
							if (secondTurnCnt != 0) {
								secondTurnCnt = 0;
								save[1].shape = stone[1].shape;
								TochangeShape(stone[1]);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, TARGETCELL)) {
							if (checkGoal(stone[1], goal, board)) {
								secondReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[1], board);
						++secondTurnCnt;
						secondturn = false;
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;

			case 'k':
				if (stone[1].row < maxRow - 1) {
					if (checkCell(board, stone[1].row + 1, stone[1].col, OBSTACLE)) {
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (secondTurnCnt == 30) {
							stone[1].shape = save[1].shape;
						}
						++stone[1].row;
						if (checkCell(board, stone[1].row, stone[1].col, CHANGECOLOR)) {
							change(stone[1]);
						}
						if (checkCell(board, stone[1].row, stone[1].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[1], sizeDown, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[1], sizeUp, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, CHANGESHAPE)) {
							if (secondTurnCnt != 0) {
								secondTurnCnt = 0;
								save[1].shape = stone[1].shape;
								TochangeShape(stone[1]);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, TARGETCELL)) {
							if (checkGoal(stone[1], goal, board)) {
								secondReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[1], board);
						++secondTurnCnt;
						secondturn = false;
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;

			case 'l':
				if (stone[1].col < maxCol - 1) {
					if (checkCell(board, stone[1].row, stone[1].col + 1, OBSTACLE)) {
						secondturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
					else {
						if (secondTurnCnt == 30) {
							stone[1].shape = save[1].shape;
						}
						++stone[1].col;
						if (checkCell(board, stone[1].row, stone[1].col, CHANGECOLOR)) {
							change(stone[1]);
						}
						if (checkCell(board, stone[1].row, stone[1].col, DOWNSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeDown(stone[1], sizeDown, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, UPSIZE)) {
							for (int i = 0; i < 4; ++i) {
								TosizeUp(stone[1], sizeUp, stone[1].row, stone[1].col, i);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, CHANGESHAPE)) {
							if (secondTurnCnt != 0) {
								secondTurnCnt = 0;
								save[1].shape = stone[1].shape;
								TochangeShape(stone[1]);
							}
						}
						if (checkCell(board, stone[1].row, stone[1].col, TARGETCELL)) {
							if (checkGoal(stone[1], goal, board)) {
								secondReachGoal = true;
							}
						}
						UpdateStoneCenter(stone[1], board);
						++secondTurnCnt;
						secondturn = false;
						firstturn = true;
						InvalidateRect(hWnd, NULL, TRUE);
						break;
					}
				}
				break;
			}
		}
		break;
	}

	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		// 칸 먼저 칠하기
		DrawCells(hDC, board);

		// 보드 격자 그리기
		DrawBoard(hDC, board);

		// 돌 2개 + 목표 돌 그리기
		DrawStone(hDC, stone[0]);
		DrawStone(hDC, stone[1]);
		DrawStone(hDC, goal);

		for (int i = 0; i < 4; ++i) {
			DrawStone(hDC, obstacle[i]);
			DrawStone(hDC, changeColor[i]);
			DrawStone(hDC, sizeDown[i]);
			DrawStone(hDC, sizeUp[i]);
			DrawStone(hDC, changeShape[i]);
		}

		RECT text;
		GetClientRect(hWnd, &text);
		if (firstReachGoal) {
			DrawText(hDC, L"Player 1 Win !!", -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // -1을 사용해서 널문자까지 읽어라 라는 의미.
			firstturn = false;
			secondturn = false;
		}
		else if (secondReachGoal) {
			DrawText(hDC, L"Player 2 Win !!", -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // -1을 사용해서 널문자까지 읽어라 라는 의미.
			firstturn = false;
			secondturn = false;
		}
		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		HideCaret(hWnd);
		break;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}