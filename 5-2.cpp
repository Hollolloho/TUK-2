#include <windows.h>
#include "5-2.h"

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 5-2";

const int pictureCnt = 2;
const int maxPicture = 25;

void SeparatePicture() {

}


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HDC hDC;
	PAINTSTRUCT ps;

	static HBITMAP firstBitmap;
	static HBITMAP secondBitmap;
	static RECT clientRt;

	static RECT imageRt[maxPicture];
	static bool separatePicture[3];
	static bool choosePicture[pictureCnt];

	switch (msg)
	{
	case WM_CREATE:
	{
		// Create 당시에 이미지 미리 로드
		firstBitmap = (HBITMAP)LoadImage(
			g_hInst,
			TEXT("cat.bmp"),
			IMAGE_BITMAP,
			0,
			0,
			LR_LOADFROMFILE | LR_CREATEDIBSECTION
		);
		secondBitmap = (HBITMAP)LoadImage(
			g_hInst,
			TEXT("fox.bmp"),
			IMAGE_BITMAP,
			0, 0,
			LR_LOADFROMFILE | LR_CREATEDIBSECTION
		);

		// 클라이언트 크기를 가져옴
		GetClientRect(hWnd, &clientRt);

		// 변수 초기화
		for (int i = 0; i < pictureCnt; ++i) {
			choosePicture[i] = false;
		}
		for (int i = 0; i < 3; ++i) {
			separatePicture[i] = false;
		}
		for (int i = 0; i < maxPicture; ++i) {
			imageRt[i] = {};
		}

		break;
	}
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case ID_PICTURE_1:
		{
			choosePicture[0] = true;
			choosePicture[1] = false;
			break;
		}
		case ID_PICTURE_2:
		{
			choosePicture[0] = false;
			choosePicture[1] = true;
			break;
		}
		case ID_SEPARATE_3:
		{
			separatePicture[0] = true;
			separatePicture[1] = false;
			separatePicture[2] = false;
			break;
		}
		case ID_GAME_ALLPICTURE:
		{
			if()
		}
		case ID_GAME_END:
		{
			DestroyWindow(hWnd);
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

		int clientW = rt.right - rt.left;
		int clientH = rt.bottom - rt.top;

		// ==============================
		// 더블버퍼링 시작
		// ==============================
		HDC memDC = CreateCompatibleDC(hDC);

		HBITMAP memBitmap = CreateCompatibleBitmap(
			hDC,
			clientW,
			clientH
		);

		HBITMAP oldMemBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

		// 배경 지우기
		FillRect(memDC, &rt, (HBRUSH)GetStockObject(WHITE_BRUSH));

		if (firstBitmap != NULL && secondBitmap != NULL)
		{
			if (choosePicture[0])
			{
				HDC hMemDC = CreateCompatibleDC(hDC);
				HBITMAP oldBitmap = (HBITMAP)SelectObject(hMemDC, firstBitmap);

				BITMAP bitmapInfo{};
				GetObject(firstBitmap, sizeof(BITMAP), &bitmapInfo);

				StretchBlt(
					memDC,	// hDC가 아니라 memDC에 먼저 그림
					0,
					0,
					clientW,
					clientH,
					hMemDC,
					0,
					0,
					bitmapInfo.bmWidth,
					bitmapInfo.bmHeight,
					SRCCOPY
				);

				SelectObject(hMemDC, oldBitmap);
				DeleteDC(hMemDC);
			}
			else if (choosePicture[1])
			{
				HDC hMemDC = CreateCompatibleDC(hDC);
				HBITMAP oldBitmap = (HBITMAP)SelectObject(hMemDC, secondBitmap);

				BITMAP bitmapInfo{};
				GetObject(secondBitmap, sizeof(BITMAP), &bitmapInfo);

				StretchBlt(
					memDC,	// hDC가 아니라 memDC에 먼저 그림
					0,
					0,
					clientW,
					clientH,
					hMemDC,
					0,
					0,
					bitmapInfo.bmWidth,
					bitmapInfo.bmHeight,
					SRCCOPY
				);

				SelectObject(hMemDC, oldBitmap);
				DeleteDC(hMemDC);
			}
		}

		// memDC에 그린 결과를 실제 화면 hDC로 복사
		BitBlt(
			hDC,
			0,
			0,
			clientW,
			clientH,
			memDC,
			0,
			0,
			SRCCOPY
		);

		// ==============================
		// 더블버퍼링 정리
		// ==============================
		SelectObject(memDC, oldMemBitmap);
		DeleteObject(memBitmap);
		DeleteDC(memDC);

		EndPaint(hWnd, &ps);
		break;
	}

	case WM_DESTROY:
	{
		if (firstBitmap != NULL && secondBitmap != NULL)
		{
			DeleteObject(firstBitmap);
			DeleteObject(secondBitmap);
			firstBitmap = NULL;
			secondBitmap = NULL;
		}

		PostQuitMessage(0);
		return 0;
	}
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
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
	WndClass.lpszMenuName = MAKEINTRESOURCE(IDR_MENU1);
	WndClass.lpszClassName = lpszClass;
	WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

	RegisterClassEx(&WndClass);

	hWnd = CreateWindow(
		lpszClass,
		lpszWindowName,
		WS_OVERLAPPEDWINDOW,
		100,
		100,
		800,
		800,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	while (GetMessage(&Message, 0, 0, 0))
	{
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}

	return (int)Message.wParam;
}