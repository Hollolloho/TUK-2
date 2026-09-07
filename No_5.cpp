#include <iostream>
#include <Windows.h>
#include <vector>

using namespace std;

const int board_size = 30;
const int cell_size = 30;
bool turn = true;	// true면 첫번째 rt, false면 두 번째 rt

struct Board
{
	int x{};
	int y{};
};

class Moving_shape
{
	RECT rect1;
	RECT rect2;
	Board board;
public:
	Moving_shape();
	void Move(WPARAM cmd);
	void Moving_right(RECT& rect);
	void Moving_left(RECT& rect);
	void Moving_up(RECT& rect);
	void Moving_Down(RECT& rect);
	void Expand_rt(RECT& rect);
	void Shrink_rt(RECT& rect);

};


Moving_shape::Moving_shape() : rect1{}, rect2{} {}

void Moving_shape::Move(WPARAM cmd)
{
	if (cmd == 'x')
	{
		if (turn)
		{
			Moving_right(rect1);
		}
		else
		{
			Moving_right(rect2);
		}
	}
	else if (cmd == 'X')
	{
		if (turn)
		{
			Moving_left(rect1);
		}
		else
		{
			Moving_left(rect2);
		}
	}
	else if (cmd == 'y')
	{
		if (turn)
		{
			Moving_up(rect1);
		}
		else
		{
			Moving_up(rect2);
		}
	}
	else if (cmd == 'Y')
	{
		if (turn)
		{
			Moving_Down(rect1);
		}
		else
		{
			Moving_Down(rect2);
		}
	}
}


void Moving_shape::Moving_right(RECT& rect)
{
	int max_size = board_size * cell_size;
	if (rect.right + cell_size < max_size)
	{
		OffsetRect(&rect, cell_size, 0);
	}
	else
	{
		OffsetRect(&rect, 0, 0);
	}
}

void Moving_shape::Moving_left(RECT& rect)
{
	int max_size = board_size * cell_size;
	if (rect.left + cell_size > 0)
	{
		OffsetRect(&rect, -cell_size, 0);
	}
	else
	{
		OffsetRect(&rect, max_size, 0);
	}
}

void Moving_shape::Moving_up(RECT& rect)
{
	int max_size = board_size * cell_size;

	if (rect.top - cell_size > 0)
	{
		OffsetRect(&rect, 0, -cell_size);
	}
	else
	{
		OffsetRect(&rect, 0, max_size);
	}
}

void Moving_shape::Moving_Down(RECT& rect)
{
	int max_size = board_size * cell_size;

	if (rect.top - cell_size > 0)
	{
		OffsetRect(&rect, 0, cell_size);
	}
	else
	{
		OffsetRect(&rect, 0, 0);
	}
}


HINSTANCE g_hInst;
LPCTSTR lpszClass = L"Warming_Up_class";
LPCTSTR lpszWindowName = L"Warming_Up_No.5";

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;
	static Moving_shape moving;
	static RECT clientRt;

	switch (msg)
	{
	case WM_CREATE:
	{
		GetClientRect(hWnd, &clientRt);

		break;
	}

	case WM_CHAR:
	{
		switch (wParam)
		{
		case 'x':
		{
			moving.Move(wParam);
			break;
		}
		case 'X':
		{
			moving.Move(wParam);
			break;
		}
		case 'y':
		{
			moving.Move(wParam);
			break;
		}
		case 'Y':
		{
			moving.Move(wParam);
			break;
		}
		case 's':
		{

			break;
		}
		case 'i':
		{

			break;
		}
		case 'l':
		{

			break;
		}
		case 'j':
		{

			break;
		}
		case 'a':
		{
			break;
		}
		case 'b':
		{

		}
		case 'q':
		{
			DestroyWindow(hWnd);
			break;
		}

		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
	}

	case WM_KEYDOWN:
	{
		switch (wParam)
		{
		case VK_OEM_PLUS:
		{
			
			break;
		}
		case VK_OEM_MINUS:
		{
			
			break;
		}
		}

		InvalidateRect(hWnd, NULL, FALSE);
		break;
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

		// 메모리 DC 내용을 실제 화면에 복사
		BitBlt(	hDC,
			0, 0,
			rt.right - rt.left,
			rt.bottom - rt.top,
			memDC,	0, 0,
			SRCCOPY);

		DeleteDC(memDC);
		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		PostQuitMessage(0);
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

	hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		100, 100, 800, 800,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
}

