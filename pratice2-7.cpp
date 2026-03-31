#include <windows.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";


LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

const int maxLine = 5;
const int maxLength = 10;
const int baseX = 0;
const int baseY = 0;
const int lineHeight = 15;

void backSpace(TCHAR str[][maxLength], int& line, int& length, int& posX, int& posY) {
	if (line >= 0 && line < maxLine) {
		if (length > 0 && length <= maxLength - 1) {
			int strLen = lstrlen(str[line]);	// 현재 문자열의 길이를 저장
			//str[line][length] = '\0';	// ??
			for (int i = length; i < strLen; ++i) {	// 문자 덮어쓰기
				str[line][i] = str[line][i + 1];
			}
			str[line][strLen - 1] = '\0';// 덮어쓴 줄의 마지막은 널로 초기화
			--posX;	// 위치 감소
			--length;	// 길이 감소
		}
		else {
			if (line > 0) {
				int prevLen = lstrlen(str[line - 1]);
				int curLen = lstrlen(str[line]);

				if (prevLen + curLen < maxLength) {
					for (int i = 0; i < curLen; ++i) {
						str[line - 1][prevLen + i] = str[line][i];
					}
					str[line][curLen + prevLen] = '\0';
				}
				else {
					--line;
					length = lstrlen(str[line]);
					posX = length;
					posY = baseY + line * lineHeight;
					return;
				}
				for (int i = line; i < maxLine - 1; ++i) {
					lstrcpy(str[i], str[i + 1]);
					for (int j = 0; j < maxLength; ++j) {
						str[i+1][j] = '\0';
					}
				}
				--line;
				length = prevLen;
				posX = length;
				posY = baseY + line * lineHeight;
			}
			/*else {
				int nextLen = lstrlen(str[line + 1]);
				int curLen = lstrlen(str[line]);
				if(nextLen > 0){	// 다음줄의 길이가 0보다 클때
					if (curLen + nextLen < maxLength) {	// 아래 문장과 위 문장의 길이가 최대 길이보다 작으면
						for (int i = 0; i < nextLen; ++i) {
							str[line][curLen + i] = str[line + 1][i];	// 현재 길이의 위치에 다음줄의 문자들을 넣음 
						}
						str[line][curLen + nextLen] = '\0';
					}
					else {	// 길이가 maxLength를 넘어서면
						length = lstrlen(str[line]); // 현재 길이는 현재 줄의 길이만큼 정함
						posX = length;	// 현재 줄의 길이 마지막에 캐럿을 둠
						posY = baseY + line * lineHeight;
						return;
					}
				}
				else {
					length = curLen;	// 다음 줄이 없는 경우 현재 줄의 길이로 받음
					posX = curLen;		// 다음 줄이 없기 떄문에 현재 줄의 길이를 기준으로 세팅함
					posY = baseY + line * lineHeight;
					return;
				}
				for (int i = line; i < maxLine - 1; ++i) {	// 다음줄에 있는걸 현재 줄로 카피
					lstrcpy(str[i], str[i + 1]);	// 여기서 복사
					for (int j = 0; j < maxLength; ++j) {	// 복사한 줄 널문자로 초기화
						str[i+1][j] = '\0';
					}
				}
				length = curLen;	// 길이는 당겨진 현재 길이
				posX = length;		// x의 위치도 당겨진 현재의 길이ㅣ
				posY = baseY + line * lineHeight;	// 어차피 길이가 0일떄라 y축 위치는 계속 첫번째 줄로 세팅
				
			}*/
		}
	}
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
		100, 100, 1280, 720,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	HDC hDC;
	PAINTSTRUCT ps;

	static TCHAR input[maxLine][maxLength]{};
	static int currentLength;
	static int currentLine;
	static int currentX;
	static int currentY;
	static int currentMaxLine;
	static int len;

	switch (msg) {
	case WM_CREATE: {
		currentLength = 0;
		currentLine = 0;
		len = 0;

		currentX = baseX;
		currentY = baseY;

		CreateCaret(hWnd, NULL, 2, 15);
		SetCaretPos(baseX, baseY);
		ShowCaret(hWnd);
		break;
	}
	case WM_CHAR: {
		hDC = GetDC(hWnd);
		if (wParam >= 32) {
			if (currentLength < maxLength - 1) {
				input[currentLine][currentLength] = wParam;
				++currentLength;
				++currentX;
				if (len < currentLength) {
					input[currentLine][currentLength] = '\0';
				}
				InvalidateRect(hWnd, NULL, TRUE);
				ReleaseDC(hWnd, hDC);
				break;
			}
			else if (currentLine < maxLine - 1) {
				++currentLine;
				currentLength = 0;
				currentX = 0;
				currentY = baseY + currentLine * 15;
				InvalidateRect(hWnd, NULL, TRUE);
				ReleaseDC(hWnd, hDC);
				break;
			}
			else if (currentLine >= maxLine - 1) {
				currentLine = 0;
				currentLength = 0;
				currentY = 0;
				currentX = 0;
				len = lstrlen(input[currentLine]);
				SetCaretPos(baseX, baseY);
				InvalidateRect(hWnd, NULL, TRUE);
				ReleaseDC(hWnd, hDC);
				break;
			}
		}
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			if (currentLine < maxLine - 1) {
				++currentLine;
				currentLength = 0;
				currentX = 0;
				currentY = baseY + currentLine * 15;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
		}
		if (wParam == VK_BACK) {
			backSpace(input, currentLine, currentLength, currentX, currentY);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_ESCAPE) {
			for (int i = 0; i < maxLine; ++i) {
				for (int j = 0; j < maxLength - 1; ++j) {
					input[i][j] = '\0';
				}
			}
			currentLine = 0;
			currentLength = 0;
			currentX = baseX;
			currentY = baseY;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);
		SIZE size{};

		for (int i = 0; i < maxLine; ++i) {
			TextOut(hDC, baseX, baseY + i * 15, input[i], lstrlen(input[i]));
		}
		if (currentX > 0) {
			GetTextExtentPoint32W(hDC, input[currentLine], currentX, &size);
		}
		SetCaretPos(size.cx, currentY);
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_DESTROY: {
		HideCaret(hWnd);
		PostQuitMessage(0);
		break;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}