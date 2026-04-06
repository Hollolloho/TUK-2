#include <windows.h>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";

const int maxLine = 10;
const int maxLength = 10;
const int baseX = 0;
const int baseY = 0;
const int lineHeight = 15;


struct NotePad {
	TCHAR pad[maxLine][maxLength]{};
	int line{};
	int length{}; // 현재 줄에서 캐럿 위치(index)
	bool checkInsert = false;
};

//입력
void EnterWParam(TCHAR str[][maxLength], WPARAM wParam, int& line, int& length) {

	if (wParam < 32) return;
	if (line < 0) return;

	int len = lstrlen(str[line]);

	// length가 현재 문자열 길이보다 앞으로 가 있으면 보정
	if (length > len) {
		length = len;
	}

	if (length < maxLength - 1) {

		str[line][length] = (TCHAR)wParam;
		++length;
		if (len < length) {
			str[line][length] = '\0';// 길이보다 length가 더 길때만 널로 초기화 
		}							// 덮어쓰기 위함.
	}
	else if (line < maxLine - 1) {
		// 줄 끝이면 다음 줄로 이동 후 문자 입력	
		++line;
		length = 0;
		str[line][length] = (TCHAR)wParam;
		++length;
		if (len < length) {	// 길이보다 length가 더 길때만 널로 초기화 
			str[line][length] = '\0';
		}
	}
	else {
		line = 0;
		length = 0;
	}
}

//엔터
void KeyEnter(int& cursorline, int& cursorIdx) {
	if (cursorline < maxLine - 1) {
		++cursorline;
		cursorIdx = 0;
	}
}

//백스페이스
void KeyBack(TCHAR str[][maxLength], int& cursorline, int& cursorIdx) {
	if (cursorline < 0 || cursorline >= maxLine) return;
	if (cursorline == 0 && cursorIdx == 0) return;

	int curLen = lstrlen(str[cursorline]);

	// 커서 위치 보정
	if (cursorIdx > curLen) cursorIdx = curLen;

	// 케이스 1: 줄 안에서 일반 백스페이스
	if (cursorIdx > 0) {
		for (int i = cursorIdx - 1; i < curLen - 1; ++i) {
			str[cursorline][i] = str[cursorline][i + 1];
		}
		str[cursorline][curLen - 1] = '\0';
		--cursorIdx;
		// 현재 cursorline 기준으로 뒤 줄들에서 한 글자씩 앞으로 당겨옴
		for (int i = cursorline; i < maxLine - 1; ++i) {
			int len = lstrlen(str[i]);
			if (len < maxLength - 1 && lstrlen(str[i + 1]) > 0) {
				str[i][len] = str[i + 1][0];       // 다음 줄 첫 글자를 현재 줄 끝에 붙임
				str[i][len + 1] = '\0';
				// 다음 줄 앞으로 당기기
				int nextLen = lstrlen(str[i + 1]);
				for (int k = 0; k < nextLen - 1; ++k) {
					str[i + 1][k] = str[i + 1][k + 1];
				}
				str[i + 1][nextLen - 1] = '\0';
			}
		}
		return;
	}

	// 케이스 2: 줄의 맨 앞에서 백스페이스
	if (cursorline > 0 && cursorIdx == 0) {
		int prevLine = cursorline - 1;
		int prevLen = lstrlen(str[prevLine]);

		// 2-1: 완전 병합 가능 (이전 줄 + 현재 줄이 maxLength 안에 들어올 때)
		if (prevLen + curLen <= maxLength - 1) {
			// 이전 줄 끝에 현재 줄 전체를 붙임
			for (int i = 0; i < curLen; ++i) {
				str[prevLine][prevLen + i] = str[cursorline][i];
			}
			str[prevLine][prevLen + curLen] = '\0';

			// 현재 줄 삭제 (아래 줄들 한 칸씩 당김)
			for (int i = cursorline; i < maxLine - 1; ++i) {
				lstrcpy(str[i], str[i + 1]);
			}
			str[maxLine - 1][0] = '\0';

			cursorIdx = prevLen;
			cursorline = prevLine;
			// 현재 cursorline 기준으로 뒤 줄들에서 한 글자씩 앞으로 당겨옴
			for (int i = cursorline; i < maxLine - 1; ++i) {
				int len = lstrlen(str[i]);
				if (len < maxLength - 1 && lstrlen(str[i + 1]) > 0) {
					str[i][len] = str[i + 1][0];       // 다음 줄 첫 글자를 현재 줄 끝에 붙임
					str[i][len + 1] = '\0';
					// 다음 줄 앞으로 당기기
					int nextLen = lstrlen(str[i + 1]);
					for (int k = 0; k < nextLen - 1; ++k) {
						str[i + 1][k] = str[i + 1][k + 1];
					}
					str[i + 1][nextLen - 1] = '\0';
				}
			}
		}
		// 2-2: 완전 병합 불가 (이전 줄 + 현재 줄이 maxLength를 초과할 때)
		else {
			int moveCnt = (maxLength - 1) - prevLen; // 이전 줄에 들어갈 수 있는 글자 수

			if (moveCnt > 0) {
				// 이전 줄 끝에 현재 줄 앞 moveCnt개 붙임
				for (int i = 0; i < moveCnt; ++i) {
					str[prevLine][prevLen + i] = str[cursorline][i];
				}
				str[prevLine][prevLen + moveCnt] = '\0';

				// 현재 줄에서 앞 moveCnt개 삭제 (앞으로 당김)
				int newCurLen = curLen - moveCnt;
				for (int i = 0; i < newCurLen; ++i) {
					str[cursorline][i] = str[cursorline][i + moveCnt];
				}
				str[cursorline][newCurLen] = '\0';
			}

			cursorIdx = prevLen;
			cursorline = prevLine;
			// 현재 cursorline 기준으로 뒤 줄들에서 한 글자씩 앞으로 당겨옴
			for (int i = cursorline; i < maxLine - 1; ++i) {
				int len = lstrlen(str[i]);
				if (len < maxLength - 1 && lstrlen(str[i + 1]) > 0) {
					str[i][len] = str[i + 1][0];       // 다음 줄 첫 글자를 현재 줄 끝에 붙임
					str[i][len + 1] = '\0';
					// 다음 줄 앞으로 당기기
					int nextLen = lstrlen(str[i + 1]);
					for (int k = 0; k < nextLen - 1; ++k) {
						str[i + 1][k] = str[i + 1][k + 1];
					}
					str[i + 1][nextLen - 1] = '\0';
				}
			}
		}
	}
}

// 인서트
void KeyInsert(TCHAR str[][maxLength], int& cursorline, int& cursorIdx, WPARAM wParam) {
	if (!(0 <= cursorline && cursorline < maxLine)) return;

	int curLen = lstrlen(str[cursorline]);	// 현재 길이
	if (!(0 <= cursorIdx && cursorIdx <= curLen)) return;

	int curline = cursorline;	// 현재 줄
	bool isLastLine = (curline == maxLine - 1);

	TCHAR carry{};
	bool hasCarry = false;
	int line = curline + 1;   // carry를 내려보낼 시작 줄

	// 1. 현재 줄에 여유가 있으면 기본 삽입
	if (curLen < maxLength - 1) {
		for (int i = curLen; i > cursorIdx; --i) {
			str[curline][i] = str[curline][i - 1];
		}
		str[curline][cursorIdx] = (TCHAR)wParam;
		str[curline][curLen + 1] = '\0';
		++cursorIdx;
		return;
	}

	// 여기부터는 현재 줄이 꽉 찬 상태
	if (isLastLine) {
		return;
	}

	// 아래 줄들 중 최소 한 줄이라도 공간이 있는지 먼저 확인
	bool canPushDown = false;
	for (int i = curline + 1; i < maxLine; ++i) {
		if (lstrlen(str[i]) < maxLength - 1) {
			canPushDown = true;
			break;
		}
	}
	if (!canPushDown) {
		return;
	}

	// 2. 현재 줄이 꽉 찼고, 커서가 줄 끝이면
	//    새 문자가 다음 줄로 내려가야 함
	if (cursorIdx == curLen) {
		carry = (TCHAR)wParam;
		hasCarry = true;

		++cursorline;
		cursorIdx = 1;
	}
	// 3. 현재 줄이 꽉 찼고, 줄 중간에 삽입
	else {
		// 현재 줄 마지막 문자를 carry로 보냄
		carry = str[curline][curLen - 1];
		hasCarry = true;

		// 현재 줄 내부 shift
		for (int i = curLen - 1; i > cursorIdx; --i) {
			str[curline][i] = str[curline][i - 1];
		}

		str[curline][cursorIdx] = (TCHAR)wParam;
		str[curline][curLen] = '\0';
		++cursorIdx;
	}

	// 4. carry를 아래 줄로 한 줄씩 내려보내기
	while (hasCarry&& line < maxLine) {
		int len = lstrlen(str[line]);

		// 현재 줄에 공간이 있으면 carry 삽입 후 종료
		if (len < maxLength - 1) {
			for (int i = len; i > 0; --i) {
				str[line][i] = str[line][i - 1];
			}
			str[line][0] = carry;
			str[line][len + 1] = '\0';
			hasCarry = false;
		}
		// 현재 줄도 꽉 차 있으면 마지막 문자를 새 carry로 바꾸고 계속 내려감
		else {
			TCHAR nextCarry = str[line][len - 1];

			for (int i = len - 1; i > 0; --i) {
				str[line][i] = str[line][i - 1];
			}
			str[line][0] = carry;

			carry = nextCarry;
			++line;
		}
	}
}
void KeyDelWord(TCHAR str[][maxLength], int& cursorline, int& cursorIdx) {
	if (!(0 <= cursorline && cursorline < maxLine)) return;

	int curLen = lstrlen(str[cursorline]);
	if (curLen == 0) return;

	// 커서가 문자열 끝보다 뒤에 가 있으면 보정
	if (cursorIdx > curLen) {
		cursorIdx = curLen;
	}

	int start = cursorIdx;   // 지울 단어의 시작
	int end = cursorIdx;     // 지울 단어의 끝 다음 위치

	// 1. 커서가 문자열 끝에 있으면, 왼쪽 단어를 지울지 판단
	//    예: "abc def|" -> def 삭제
	if (cursorIdx == curLen) {
		int i = curLen - 1;

		// 끝의 공백은 건너뜀
		while (i >= 0 && str[cursorline][i] == ' ') {
			--i;
		}
		if (i < 0) return; // 전부 공백이면 삭제할 단어 없음

		end = i + 1;

		// 단어 시작 찾기
		while (i >= 0 && str[cursorline][i] != ' ') {
			--i;
		}
		start = i + 1;
	}
	else {
		// 2. 커서가 공백 위에 있으면 오른쪽 단어 찾기
		if (str[cursorline][cursorIdx] == ' ') {
			int i = cursorIdx;

			// 연속 공백 건너뜀
			while (i < curLen && str[cursorline][i] == ' ') {
				++i;
			}
			if (i >= curLen) return; // 오른쪽에 단어 없음

			start = i;

			// 단어 끝 찾기
			while (i < curLen && str[cursorline][i] != ' ') {
				++i;
			}
			end = i;
		}
		// 3. 커서가 단어 위에 있으면, 현재 단어의 시작/끝 찾기
		else {
			int i = cursorIdx;

			// 시작 찾기
			while (i > 0 && str[cursorline][i - 1] != ' ') {
				--i;
			}
			start = i;

			i = cursorIdx;

			// 끝 찾기
			while (i < curLen && str[cursorline][i] != ' ') {
				++i;
			}
			end = i;
		}
	}

	// start ~ end-1 까지가 삭제할 단어
	// 뒤 문자들을 앞으로 당김
	int delLen = end - start;
	for (int i = start; i + delLen <= curLen; ++i) {
		str[cursorline][i] = str[cursorline][i + delLen];
	}

	// 커서 위치 유지
	// 단, 삭제 후 새 길이보다 크면 맨 뒤로 이동
	int newLen = lstrlen(str[cursorline]);
	if (cursorIdx > newLen) {
		cursorIdx = newLen;
	}
}
//왼쪽 방향키
void KeyLeft(TCHAR str[][maxLength], int& cursorline, int& cursorIdx) {
	if (cursorIdx > 0) {
		--cursorIdx;
	}
	else if (cursorline > 0) {
		int prevLen = lstrlen(str[cursorline - 1]);
		--cursorline;
		cursorIdx = prevLen;
	}
}
//오른쪽 방향키
void KeyRight(TCHAR str[][maxLength], int& cursorline, int& cursorIdx) {
	int len = lstrlen(str[cursorline]);
	if (cursorIdx < len) {
		++cursorIdx;
	}
	else if (cursorIdx == len && cursorline < maxLine - 1) {
		int nextLen = lstrlen(str[cursorline + 1]);
		if (nextLen > 0) {
			++cursorline;
			cursorIdx = 0;
		}
	}
}
//위쪽 방향키
void KeyUp(TCHAR str[][maxLength], int& line, int& length) {
	int curLen = lstrlen(str[line]);
	if (line > 0) {
		int prevLen = lstrlen(str[line - 1]);
		if (curLen > prevLen) {
			--line;
			length = prevLen;
		}
		else {
			--line;
		}
	}
	else {
		line = 0;
	}
}

// 아래 방향키
void KeyDown(TCHAR str[][maxLength], int& line, int& length) {
	int curLen = lstrlen(str[line]);
	if (line < maxLine - 1) {
		int nextLen = lstrlen(str[line + 1]);
		if (curLen < nextLen) {
			++line;
		}
		else if (curLen > nextLen) {
			++line;
			if (length == curLen) {
				length = nextLen;
			}

		}
		else {
			if (curLen == 0) {	// 현재줄이 0이면 리턴
				return;			// 어렵게 생각하지 말고 한줄 증가하면 그 다음줄은 현재줄이 됨
			}					// 그래서 굳이 다다음줄을 안봐도 됨.
			else {	// 아닐경우 한줄 증가
				++line;
			}
		}
	}
}

void KeyEnd(TCHAR str[][maxLength], int& line, int& length) {
	int curLen = lstrlen(str[line]);

	if (curLen < maxLength - 1) {
		length = curLen;
	}
	else if (curLen >= maxLength - 1) {
		if (line < maxLine - 1) {
			++line;
			length = 0;
		}
	}
}
void KeyPageUp(TCHAR str[][maxLength], int& cursorline, int& cursorIdx) {
	int line = cursorline - 3;

	if (line == -1) {
		cursorline = maxLine - 1;
	}
	else if (line == -2) {
		cursorline = maxLine - 2;
	}
	else if (line == -3) {
		cursorline = maxLine - 3;
	}
	else {
		cursorline -= 3;
	}
}

void KeyPageDown(TCHAR str[][maxLength], int& line, int& length) {
	if (line < maxLine - 3) {
		line += 3;
	}
	else {
		if (line + 3 > maxLine - 1) {
			int lastLine = (line + 3) - maxLine;
			line = lastLine;
		}
	}
}

//ESC
void KeyEscape(TCHAR str[][maxLength], int& line, int& length) {
	for (int i = 0; i < maxLine; ++i) {
		for (int k = 0; k < maxLength; ++k) {
			str[i][k] = '\0';
		}
	}
	line = 0;
	length = 0;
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
		100, 100, 1280, 720,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);

	while (GetMessage(&Message, 0, 0, 0)) {
		TranslateMessage(&Message);
		DispatchMessage(&Message);
	}
	return (int)Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	HDC hDC;
	PAINTSTRUCT ps;
	static NotePad note;

	switch (msg) {
	case WM_CREATE: {
		CreateCaret(hWnd, NULL, 2, 15);
		SetCaretPos(baseX, baseY);
		ShowCaret(hWnd);
		break;
	}
	case WM_CHAR: {
		if (!note.checkInsert) {
			if (wParam >= 32) {
				EnterWParam(note.pad, wParam, note.line, note.length);
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		else {
			if (wParam >= 32) {
				KeyInsert(note.pad, note.line, note.length, wParam);
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
		}
		break;
	}
	case WM_KEYDOWN: {
		if (wParam == VK_RETURN) {
			KeyEnter(note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_LEFT) {
			KeyLeft(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_RIGHT) {
			KeyRight(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_UP) {
			KeyUp(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_DOWN) {
			KeyDown(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_HOME) {
			note.length = 0;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_END) {
			KeyEnd(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_NEXT) {
			KeyPageDown(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_INSERT) {
			note.checkInsert = !note.checkInsert;
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_TAB) {
			for (int i = 0; i < 4; ++i) {
				KeyInsert(note.pad, note.line, note.length, ' ');
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_PRIOR) {
			KeyPageUp(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_BACK) {
			KeyBack(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_DELETE) {
			KeyDelWord(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (wParam == VK_ESCAPE) {
			KeyEscape(note.pad, note.line, note.length);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		break;
	}
	case WM_PAINT: {
		hDC = BeginPaint(hWnd, &ps);

		SIZE size{};

		for (int i = 0; i < maxLine; ++i) {
			TextOut(hDC, baseX, baseY + i * lineHeight, note.pad[i], lstrlen(note.pad[i]));
		}

		int lineLen = lstrlen(note.pad[note.line]);
		int drawLen = note.length;

		// 안정화: 캐럿 계산 전에 length 보정
		if (drawLen > lineLen) {
			drawLen = lineLen;
		}

		if (drawLen > 0) {
			GetTextExtentPoint32W(hDC, note.pad[note.line], drawLen, &size);
		}

		SetCaretPos(baseX + size.cx, baseY + note.line * lineHeight);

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