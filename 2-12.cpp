#include <windows.h>
#include <random>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Practice 2-12";

// =========================
// 랜덤 관련 전역 객체
// =========================
std::random_device rd;
std::mt19937 gen(rd());

// 랜덤 색상용
std::uniform_int_distribution<int> ucd(0, 255);

// 랜덤 모양용
// 0 ~ 3 을 ShapeType enum 값에 그대로 대응시킴
std::uniform_int_distribution<int> uShape(0, 3);

// =========================
// 보드 관련 상수
// =========================
const int maxRow = 40;   // 행 개수
const int maxCol = 40;   // 열 개수
const int margin = 20;   // 클라이언트 영역에서 보드 바깥 여백
const int padding = 4;   // 한 칸 안에서 돌이 차지하지 않을 여백

// =========================
// [수정] CellType = "칸의 종류"
// 원본은 여기와 돌 모양 개념이 섞이기 쉬웠음
// =========================
enum CellType {
	EMPTY,
	OBSTACLE,
	CHANGECOLOR,
	DOWNSIZE,
	UPSIZE,
	CHANGESHAPE,
	TARGETCELL
};

// =========================
// [추가] ShapeType = "돌의 모양"
// 칸 종류와 돌 모양은 역할이 다르므로 분리
// =========================
enum ShapeType {
	TRIANGLE,
	RECTANGLE_SHAPE,
	CIRCLE,
	ELLIPSE_SHAPE
};

// =========================
// 각 칸의 상태를 저장하는 구조체
// =========================
struct Cell {
	CellType type{ EMPTY };
	COLORREF color{ RGB(255, 255, 255) };
	int value{ 0 };           // 확대/축소 단계 같은 값 저장용
	bool passable{ true };    // 통과 가능한지 여부
};

// =========================
// 보드 전체 정보를 저장하는 구조체
// 원본에서는 startX, endX 같은 값이 Board 밖 static 변수로 있었음
// -> Board 안으로 넣어서 "보드 정보는 Board가 다 가진다"로 정리
// =========================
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

// =========================
// [추가] 돌 정보를 저장하는 구조체
// 원본 코드에서는 Stone을 쓰고 있었지만 구조체 정의가 보이지 않았음
// 중심 기준으로 저장하면 크기가 바뀌어도 가운데 정렬이 쉬움
// =========================
struct Stone {
	int row{};           // 보드 상의 행 위치
	int col{};           // 보드 상의 열 위치
	int centerX{};       // 실제 화면상 중심 X
	int centerY{};       // 실제 화면상 중심 Y
	int size{};          // 돌의 전체 크기
	COLORREF color{};    // 돌 색
	ShapeType shape{};   // 돌 모양
};

// =========================
// 랜덤 색 생성
// =========================
COLORREF makeRandomColor() {
	return RGB(ucd(gen), ucd(gen), ucd(gen));
}

// =========================
// [수정] 랜덤 모양 생성
// 원본은 randomShape(Stone& s)로 바로 s.type을 바꾸고 있었는데
// 이제는 Stone.shape에 넣어야 하므로 "반환형 함수"가 더 자연스럽다
// =========================
ShapeType MakeRandomShape() {
	return static_cast<ShapeType>(uShape(gen));
}

// =========================
// [수정] 랜덤 크기 생성
// Board.cellSize를 바꾸는 것이 아니라
// "그 칸 안에 들어갈 돌의 크기"만 랜덤으로 정함
// =========================
int MakeRandomSize(int cellSize, int padding) {
	int maxSize = cellSize - padding * 2;

	// 너무 작으면 distribution 범위가 이상해질 수 있으니 보정
	if (maxSize < 10) {
		maxSize = 10;
	}

	std::uniform_int_distribution<int> uSize(6, maxSize);
	return uSize(gen);
}


void MakeRandomPos(Board& b, int& row, int& col) {

	std::uniform_int_distribution uin(0, 39);   // 가로 세로 공통사용
	bool flag = true;
	int x = uin(gen);
	int y = uin(gen);
	while (flag) {
		if (b.cells[y][x].type == EMPTY) {
			row = x;
			col = y;
			b.cells[y][x].type = OBSTACLE;
			flag = false;
		}
		else {
			x = uin(gen);
			y = uin(gen);
		}
	}
}

// =========================
// [추가] 보드 전체 좌표 계산
// WM_CREATE에서 보드 크기/좌표 계산용
// =========================
void InitBoard(Board& board, const RECT& rect) {
	int usableW = (rect.right - rect.left) - margin * 2;
	int usableH = (rect.bottom - rect.top) - margin * 2;

	board.cellSize = min(usableW / board.cols, usableH / board.rows);
	board.startX = rect.left + margin;
	board.startY = rect.top + margin;
	board.endX = board.startX + board.cellSize * board.cols;
	board.endY = board.startY + board.cellSize * board.rows;
}

// =========================
// [추가] 보드의 모든 칸을 EMPTY로 초기화
// =========================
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

// =========================
// [추가] 목표 칸 표시
// 목표 "돌"과 목표 "칸"을 분리해서 생각하기 위한 함수
// =========================
void MarkTargetCell(Board& board, int row, int col) {
	board.cells[row][col].type = TARGETCELL;
	board.cells[row][col].color = RGB(255, 220, 255);
	board.cells[row][col].passable = true;
}

// =========================
// [추가] row, col을 실제 화면 중심 좌표로 변환
// =========================
void UpdateStoneCenter(Stone& s, const Board& board) {
	s.centerX = board.startX + s.col * board.cellSize + board.cellSize / 2;
	s.centerY = board.startY + s.row * board.cellSize + board.cellSize / 2;
}

// =========================
// [수정] 돌 초기화
// 원본의 InitStone은 startX/startY/cellSize/type을 직접 받아서
// 반쯤 좌표 계산용/반쯤 상태 저장용으로 섞여 있었음
// -> now: row, col 저장 -> 모양/색/크기 결정 -> 중심 계산
// =========================
void InitStone(Stone& s, int row, int col, const Board& board) {
	s.row = row;
	s.col = col;
	s.shape = MakeRandomShape();
	s.color = makeRandomColor();
	s.size = MakeRandomSize(board.cellSize, padding);
	UpdateStoneCenter(s, board);
}
// 장애물
void InitObstacleStone(Stone& s, int row, int col, Board& b) {
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	s.color = RGB(255, 0, 0);	//빨간색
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
	COLORREF makeColor[3]{ RGB(1,0,255), RGB(95, 0, 255), RGB(255,0,221) };	// 파란색은 10%축소, 보라색은 20% 축소, 핑크색은 30% 축소
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	if (num > 3) {
		num = 2;
	}
	s.color = makeColor[num];
	s.size = b.cellSize;
	b.cells[row][col].type = CHANGECOLOR;
	UpdateStoneCenter(s, b);
}
//확대
void InitUpStone(Stone& s, int row, int col, Board& b, int num) {
	COLORREF makeColor[3]{ RGB(255,94,0), RGB(134, 229, 127), RGB(92,209,229) };	// 주황색 10% 확대, 연두색 20% 확대, 하늘색 30%확대
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	if (num > 3) {
		num = 2;
	}
	s.color = makeColor[num];
	s.size = b.cellSize;
	b.cells[row][col].type = CHANGECOLOR;
	UpdateStoneCenter(s, b);
}
// 모양 변경
void InitShapeStone(Stone& s, int row, int col, Board& b) {
	s.row = row;
	s.col = col;
	s.shape = RECTANGLE_SHAPE;
	s.color = RGB(3,0,102);	// 네이비
	s.size = b.cellSize;
	b.cells[row][col].type = CHANGECOLOR;
	UpdateStoneCenter(s, b);
}


// =========================
// [추가] 칸 색을 실제로 화면에 그림
// EMPTY가 아닌 칸만 칠함
// =========================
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

// =========================
// [추가] 보드 외곽 + 격자 그리기
// =========================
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

// =========================
// [수정] 돌 그리기
// 원본은 s.type / s.stoneX / s.stoneY 기반
// -> now: s.shape / s.centerX / s.centerY 기반
// 브러시 생성/복구/삭제도 이 함수 안에서 마무리
// =========================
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
void CrashObstacle(Board& b, int col, int row) {
	if (b.cells[row][col].type == OBSTACLE) {
		b.cells[row][col].passable = false;
	}
}


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// =========================
// WinMain
// =========================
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
		100, 100, 1000, 1000,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return 0;
}

// =========================
// WndProc
// =========================
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HDC hDC;
	PAINTSTRUCT ps;
	RECT rect;

	// [수정]
	// 보드 전체 정보는 Board 구조체 안에 넣음
	static Board board{};

	// 0번 돌 = 좌상단 시작
	// 1번 돌 = 우상단 시작
	static Stone stone[2]{};
	// 여기부터는 특수칸
	static Stone obstacle[4];
	static Stone changeColor[4];
	static Stone sizeDown[4];
	static Stone sizeUp[4];
	static Stone changeShape[4];

	// 목표 돌
	static Stone goal{};

	// 턴 정보
	// 지금은 선언만 유지하고, WM_PAINT에서 바꾸지 않음
	static bool turn = true;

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

		// 목표 칸 표시
		MarkTargetCell(board, maxRow - 1, maxCol / 2);

		break;
	}

	case WM_KEYDOWN:
	{
		int key = tolower((unsigned char)wParam);

		if (turn) {   // player 1 차례
			switch (key) {
			case 'w':
				if (stone[0].row > 0) {
					CrashObstacle(board, stone[0].col, stone[0].row - 1);
					if (board.cells[stone[0].row-1][stone[0].col].passable == false) {
						turn = true;
					}
					else {
						--stone[0].row;
						UpdateStoneCenter(stone[0], board);
						turn = false;
					}
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'a':
				if (stone[0].col > 0) {
					CrashObstacle(board, stone[0].col - 1, stone[0].row);
					if (board.cells[stone[0].row][stone[0].col - 1].passable == false) {
						turn = true;
					}
					else {
						--stone[0].col;
						UpdateStoneCenter(stone[0], board);
						turn = false;
					}
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 's':
				if (stone[0].row < maxRow - 1) {
					CrashObstacle(board, stone[0].col, stone[0].row + 1);
					if (board.cells[stone[0].row + 1][stone[0].col].passable == false) {
						turn = true;
					}
					else {
						++stone[0].row;
						UpdateStoneCenter(stone[0], board);
						turn = false;
					}
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'd':
				CrashObstacle(board, stone[0].col +1, stone[0].row);
				if (board.cells[stone[0].row][stone[0].col + 1].passable == false) {
					turn = true;
				}
				else {
					++stone[0].col;
					UpdateStoneCenter(stone[0], board);
					turn = false;
				}
				InvalidateRect(hWnd, NULL, TRUE);
			}
		}
		else {        // player 2 차례
			switch (key) {
			case 'i':
				if (stone[1].row > 0) {
					--stone[1].row;
					UpdateStoneCenter(stone[1], board);
					turn = true;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'j':
				if (stone[1].col > 0) {
					--stone[1].col;
					UpdateStoneCenter(stone[1], board);
					turn = true;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'k':
				if (stone[1].row < maxRow - 1) {
					++stone[1].row;
					UpdateStoneCenter(stone[1], board);
					turn = true;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case 'l':
				if (stone[1].col < maxCol - 1) {
					++stone[1].col;
					UpdateStoneCenter(stone[1], board);
					turn = true;
					InvalidateRect(hWnd, NULL, TRUE);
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

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}