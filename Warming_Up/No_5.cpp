#include <iostream>
#include <Windows.h>
#include <cstdio>
#include <string>
#include <limits>

using namespace std;

const int min_board_size = 10;
const int max_board_size = 40;
const int init_board_size = 30;
const int cell_size = 30;
static int board_size = init_board_size;
static bool turn = true;	// true면 첫번째 rt, false면 두 번째 rt

struct Board
{
	
	RECT cells[max_board_size][max_board_size]{};
	Board();
	void Draw(HDC hDC) const;
};

class Moving_shape
{
	RECT rect1;
	RECT rect2;
	Board board;
	wstring area_text;
public:
	Moving_shape();
	void Set_Rectangles(
		int x1, int y1, int x2, int y2,
		int x3, int y3, int x4, int y4);
	void Draw(HDC hDC) const;
	void Move(WPARAM cmd);
	void Expand_rt(WPARAM cmd);
	bool Resize_board(WPARAM cmd);
};

Board::Board()
{
	for (int y = 0; y < max_board_size; ++y)
	{
		for (int x = 0; x < max_board_size; ++x)
		{
			SetRect(
				&cells[y][x],
				x * cell_size,
				y * cell_size,
				(x + 1) * cell_size,
				(y + 1) * cell_size
			);
		}
	}
}

void Board::Draw(HDC hDC) const
{
	HBRUSH gridBrush = CreateSolidBrush(RGB(210, 210, 210));

	for (int y = 0; y < board_size; ++y)
	{
		for (int x = 0; x < board_size; ++x)
		{
			FrameRect(hDC, &cells[y][x], gridBrush);
		}
	}

	DeleteObject(gridBrush);
}

int Get_Wrapped_Parts(const RECT& source, RECT parts[4])
{
	const int max_size = board_size * cell_size;
	const RECT boardRt{ 0, 0, max_size, max_size };
	int xOffsets[2]{ 0, 0 };
	int yOffsets[2]{ 0, 0 };
	int xCount = 1;
	int yCount = 1;

	if (source.left < 0)
		xOffsets[xCount++] = max_size;
	else if (source.right > max_size)
		xOffsets[xCount++] = -max_size;

	if (source.top < 0)
		yOffsets[yCount++] = max_size;
	else if (source.bottom > max_size)
		yOffsets[yCount++] = -max_size;

	int partCount = 0;
	for (int y = 0; y < yCount; ++y)
	{
		for (int x = 0; x < xCount; ++x)
		{
			RECT shifted = source;
			OffsetRect(&shifted, xOffsets[x], yOffsets[y]);

			RECT visible{};
			if (IntersectRect(&visible, &shifted, &boardRt))
				parts[partCount++] = visible;
		}
	}

	return partCount;
}

void Normalize_Moved_Rect(RECT& rect)
{
	const int max_size = board_size * cell_size;

	while (rect.left >= max_size)
		OffsetRect(&rect, -max_size, 0);
	while (rect.right <= 0)
		OffsetRect(&rect, max_size, 0);
	while (rect.top >= max_size)
		OffsetRect(&rect, 0, -max_size);
	while (rect.bottom <= 0)
		OffsetRect(&rect, 0, max_size);
}

Moving_shape::Moving_shape() : rect1{}, rect2{} {}

void Moving_shape::Set_Rectangles(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4)
{
	// 입력 좌표를 셀의 경계로 사용한다. (1, 1)~(2, 2)는 한 칸이다.
	SetRect(&rect1,
		x1 * cell_size, y1 * cell_size,
		x2 * cell_size, y2 * cell_size);

	SetRect(&rect2,
	x3 * cell_size, y3 * cell_size,
	x4 * cell_size, y4 * cell_size);

	area_text.clear();
}

void Moving_shape::Draw(HDC hDC) const
{
	board.Draw(hDC);

	HBRUSH rect1Brush = CreateSolidBrush(RGB(80, 150, 255));
	HBRUSH rect2Brush = CreateSolidBrush(RGB(255, 120, 120));
	HBRUSH intersectBrush = CreateSolidBrush(RGB(180, 80, 220));
	HBRUSH frameBrush = (HBRUSH)GetStockObject(BLACK_BRUSH);
	RECT rect1Parts[4]{};
	RECT rect2Parts[4]{};
	const int rect1PartCount = Get_Wrapped_Parts(rect1, rect1Parts);
	const int rect2PartCount = Get_Wrapped_Parts(rect2, rect2Parts);

	for (int i = 0; i < rect1PartCount; ++i)
		FillRect(hDC, &rect1Parts[i], rect1Brush);
	for (int i = 0; i < rect2PartCount; ++i)
		FillRect(hDC, &rect2Parts[i], rect2Brush);

	// 반대편에 나뉘어 표시된 조각끼리의 겹침도 검사한다.
	for (int first = 0; first < rect1PartCount; ++first)
	{
		for (int second = 0; second < rect2PartCount; ++second)
		{
			RECT intersectRt{};
			if (IntersectRect(
				&intersectRt,
				&rect1Parts[first],
				&rect2Parts[second]))
			{
				FillRect(hDC, &intersectRt, intersectBrush);
			}
		}
	}

	for (int i = 0; i < rect1PartCount; ++i)
		FrameRect(hDC, &rect1Parts[i], frameBrush);
	for (int i = 0; i < rect2PartCount; ++i)
		FrameRect(hDC, &rect2Parts[i], frameBrush);

	if (!area_text.empty())
	{
		RECT textRt{ 5, 5, 300, 35 };
		SetBkMode(hDC, TRANSPARENT);
		SetTextColor(hDC, RGB(0, 0, 0));
		DrawText(hDC, area_text.c_str(), -1, &textRt,
			DT_LEFT | DT_TOP | DT_SINGLELINE);
	}

	DeleteObject(rect1Brush);
	DeleteObject(rect2Brush);
	DeleteObject(intersectBrush);
}

void Moving_shape::Move(WPARAM cmd)
{
	RECT& rect = turn ? rect1 : rect2;

	if (cmd == 'x') // x축 오른쪽으로 한 칸 이동
		OffsetRect(&rect, cell_size, 0);
	else if (cmd == 'X') // x축 왼쪽으로 한 칸 이동
		OffsetRect(&rect, -cell_size, 0);
	else if (cmd == 'y') // y축 위쪽으로 한 칸 이동
		OffsetRect(&rect, 0, -cell_size);
	else if (cmd == 'Y') // y축 아래쪽으로 한 칸 이동
		OffsetRect(&rect, 0, cell_size);

	Normalize_Moved_Rect(rect);
}

void Moving_shape::Expand_rt(WPARAM cmd)
{
	RECT& rt = turn ? rect1 : rect2;

	const int max_size = board_size * cell_size;
	const int width = rt.right - rt.left;
	const int height = rt.bottom - rt.top;

	const bool canExpandX =
		rt.left - cell_size >= 0 &&
		rt.right + cell_size <= max_size;
	const bool canExpandY =
		rt.top - cell_size >= 0 &&
		rt.bottom + cell_size <= max_size;
	const bool canShrinkX = width - cell_size * 2 >= cell_size;
	const bool canShrinkY = height - cell_size * 2 >= cell_size;

	if (cmd == 's') // x축과 y축을 각각 한 칸씩 확대
	{ 
		if (canExpandX)
			InflateRect(&rt, cell_size, 0);
		if (canExpandY)
			InflateRect(&rt, 0, cell_size);
	}
	else if (cmd == 'S') // x축과 y축을 각각 한 칸씩 축소
	{
		if (canShrinkX)
			InflateRect(&rt, -cell_size, 0);
		if (canShrinkY)
			InflateRect(&rt, 0, -cell_size);
	}
	else if (cmd == 'i') // x축을 한 칸 확대
	{
		if (canExpandX)
			InflateRect(&rt, cell_size, 0);
	}
	else if (cmd == 'I') // x축을 한 칸 축소
	{
		if (canShrinkX)
			InflateRect(&rt, -cell_size, 0);
	}
	else if (cmd == 'j') // y축을 한 칸 확대
	{
		if (canExpandY)
			InflateRect(&rt, 0, cell_size);
	}
	else if (cmd == 'J') // y축을 한 칸 축소
	{
		if (canShrinkY)
			InflateRect(&rt, 0, -cell_size);
	}
	else if (cmd == 'a') // x축 확대, y축 축소
	{
		if (canExpandX)
			InflateRect(&rt, cell_size, 0);
		if (canShrinkY)
			InflateRect(&rt, 0, -cell_size);
	}
	else if (cmd == 'A') // x축 축소, y축 확대
	{
		if (canShrinkX)
			InflateRect(&rt, -cell_size, 0);
		if (canExpandY)
			InflateRect(&rt, 0, cell_size);
	}
	else if (cmd == 'b') // 선택된 사각형의 면적 출력
	{
		int dx = (rt.right - rt.left) / cell_size;
		int dy = (rt.bottom - rt.top) / cell_size;

		int area = dx * dy;

		area_text = L"Area: " + to_wstring(area);
	}
}

bool Moving_shape::Resize_board(WPARAM cmd)
{
	if (cmd == 'c' && board_size < max_board_size) // 보드를 한 칸 확대
	{
		++board_size;
		return true;
	}

	if (cmd == 'd' && board_size > min_board_size) // 보드를 한 칸 축소
	{
		const int newMaxSize = (board_size - 1) * cell_size;
		const bool rect1Inside =
			rect1.left >= 0 && rect1.top >= 0 &&
			rect1.right <= newMaxSize && rect1.bottom <= newMaxSize;
		const bool rect2Inside =
			rect2.left >= 0 && rect2.top >= 0 &&
			rect2.right <= newMaxSize && rect2.bottom <= newMaxSize;

		if (rect1Inside && rect2Inside)
		{

			--board_size;
			return true;
		}
	}

	return false;
}


HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Warming_Up_class";
LPCTSTR lpszWindowName = L"Warming_Up_No.5";
Moving_shape moving;

bool Input_Rectangles()
{
	while (true)
	{
		int x1, y1, x2, y2;
		int x3, y3, x4, y4;

		cout << "Input first rectangle (x1 y1 x2 y2): ";
		if (!(cin >> x1 >> y1 >> x2 >> y2))
		{
			if (cin.eof())
				return false;

			cin.clear();
			cin.ignore((numeric_limits<streamsize>::max)(), '\n');
			cout << "잘못된 좌표 입력입니다.\n";
			continue;
		}

		const bool firstValid =
			0 <= x1 && x1 < x2 && x2 <= board_size &&
			0 <= y1 && y1 < y2 && y2 <= board_size;

		if (!firstValid)
		{
			cout << "잘못된 좌표 입력입니다.\n";
			continue;
		}

		cout << "Input second rectangle (x1 y1 x2 y2): ";
		if (!(cin >> x3 >> y3 >> x4 >> y4))
		{
			if (cin.eof())
				return false;

			cin.clear();
			cin.ignore((numeric_limits<streamsize>::max)(), '\n');
			cout << "잘못된 좌표 입력입니다.\n";
			continue;
		}

		const bool secondValid =
			0 <= x3 && x3 < x4 && x4 <= board_size &&
			0 <= y3 && y3 < y4 && y4 <= board_size;

		if (!secondValid)
		{
			cout << "잘못된 좌표 입력입니다.\n";
			continue;
		}

		moving.Set_Rectangles(x1, y1, x2, y2, x3, y3, x4, y4);
		return true;
	}
}

void Resize_Window_To_Board(HWND hWnd)
{
	RECT windowRt{ 0, 0, board_size * cell_size, board_size * cell_size };
	AdjustWindowRect(&windowRt, WS_OVERLAPPEDWINDOW, FALSE);

	SetWindowPos(hWnd, NULL, 0, 0,
		windowRt.right - windowRt.left,
		windowRt.bottom - windowRt.top,
		SWP_NOMOVE | SWP_NOZORDER );
}

void Input_Key(HWND hWnd, WPARAM cmd)
{
	switch (cmd)
	{
	case 'x': // 선택된 사각형을 x축 오른쪽으로 이동
	case 'X': // 선택된 사각형을 x축 왼쪽으로 이동
	case 'y': // 선택된 사각형을 y축 위쪽으로 이동
	case 'Y': // 선택된 사각형을 y축 아래쪽으로 이동
		moving.Move(cmd);
		turn = !turn;
		break;

	case 's': // 선택된 사각형의 x축과 y축 확대
	case 'S': // 선택된 사각형의 x축과 y축 축소
	case 'i': // 선택된 사각형의 x축 확대
	case 'I': // 선택된 사각형의 x축 축소
	case 'j': // 선택된 사각형의 y축 확대
	case 'J': // 선택된 사각형의 y축 축소
	case 'a': // 선택된 사각형의 x축 확대, y축 축소
	case 'A': // 선택된 사각형의 x축 축소, y축 확대
	case 'b': // 선택된 사각형의 면적 출력
		moving.Expand_rt(cmd);
		turn = !turn;
		break;

	case 'c': // 보드를 한 칸 확대하고 선택 상태 유지
	case 'd': // 보드를 한 칸 축소하고 선택 상태 유지
		if (moving.Resize_board(cmd))
			Resize_Window_To_Board(hWnd);
		break;

	case 'r': // 보드, 사각형 좌표, 선택 상태 초기화
		SetForegroundWindow(GetConsoleWindow());
		board_size = init_board_size;

		if (Input_Rectangles())
		{
			turn = true;
			Resize_Window_To_Board(hWnd);
			SetForegroundWindow(hWnd);
		}
		break;

	case 'q': // 프로그램 종료
		PostQuitMessage(0);
		break;

	default: // 정의되지 않은 키는 무시
		return;
	}

	InvalidateRect(hWnd, NULL, FALSE);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static RECT clientRt;

	switch (msg)
	{
	case WM_CREATE:
	{
		FILE* consoleStream = nullptr;
		if (AllocConsole())
		{
			freopen_s(&consoleStream, "CONIN$", "r", stdin);
			freopen_s(&consoleStream, "CONOUT$", "w", stdout);
		}

		if (!Input_Rectangles())
		{
			return -1;
		}

		GetClientRect(hWnd, &clientRt);

		return 0;
	}

	case WM_CHAR:
	{
		Input_Key(hWnd, wParam);
		return 0;
	}
	case WM_PAINT:
	{
		hDC = BeginPaint(hWnd, &ps);

		RECT rt{};
		GetClientRect(hWnd, &rt);

		// 더블버퍼링
		HDC memDC = CreateCompatibleDC(hDC);
		HBITMAP memBitmap = CreateCompatibleBitmap(
			hDC,
			rt.right - rt.left,
			rt.bottom - rt.top
		);
		HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);


		// 배경 흰색으로 채우기
		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		moving.Draw(memDC);

		// 메모리 DC 내용을 실제 화면에 복사
		BitBlt(	hDC,
			0, 0,
			rt.right - rt.left,
			rt.bottom - rt.top,
			memDC,	0, 0,
			SRCCOPY);

		SelectObject(memDC, oldBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);
		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		DestroyWindow(hWnd);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}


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

	RECT windowRt{ 0, 0, board_size * cell_size, board_size * cell_size };
	AdjustWindowRect(&windowRt, WS_OVERLAPPEDWINDOW, FALSE);

	hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		100, 100,
		windowRt.right - windowRt.left,
		windowRt.bottom - windowRt.top,
		NULL, NULL, hInstance, NULL
	);
	if (hWnd == NULL)
	{
		return 0;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return static_cast<int>(Message.wParam);
}

// 프로젝트가 Console 하위 시스템으로 설정되어 있어 필요한 진입점.
int main()
{
	return WinMain(
		GetModuleHandle(NULL),
		NULL,
		GetCommandLineA(),
		SW_SHOWDEFAULT
	);
}

