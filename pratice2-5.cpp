#include <windows.h>
#include <random>

std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution uidX(100, 500);
std::uniform_int_distribution uidY(100, 400);
std::uniform_int_distribution ucd(0, 255);

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Window";

const int maxLine = 5;
const int maxLength = 20;
const int lineHeight = 15;
int baseX;
int baseY;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// [수정 1] backSpace 함수에 saveY 매개변수 추가
// 기존 문제: backSpace 내부에서 posY를 계산할 때 saveY를 몰랐기 때문에
//           윗줄로 올라갈 때 posY = baseY + line * lineHeight 로만 계산했음
//           → 엔터로 문단이 아래로 내려간 상태라면 posY가 틀려짐
// 수정 방향: saveY를 인자로 받아서 posY = baseY + saveY + line * lineHeight 로 정확히 계산
void backSpace(TCHAR str[][maxLength], int& line, int& length, int& posX, int& posY, int saveY) {
    if (line >= 0 && line < maxLine) {
        if (length > 0 && length <= maxLength - 1) {
            int strLen = lstrlen(str[line]);

            // [수정 2] 기존 backSpace의 삭제 로직 버그 수정
            // 기존: str[line][length] = '\0' 으로 커서 위치를 먼저 지운 뒤 뒤 문자를 당겼음
            //       → 커서가 문자열 중간에 있을 때 커서 위치 문자가 사라지는 문제 발생
            // 수정: length-1 (커서 바로 앞 문자) 부터 뒤 문자들을 한 칸씩 앞으로 당김
            //       → 커서 앞의 문자 하나만 정확히 삭제됨
            for (int i = length - 1; i < strLen - 1; ++i) {
                str[line][i] = str[line][i + 1];
            }
            str[line][strLen - 1] = '\0';
            --length;
            --posX;
        }
        else if (length == 0) {
            // 커서가 줄의 맨 앞에 있을 때: 윗줄로 올라감
            if (line > 0) {
                --line;
                length = lstrlen(str[line]);
                posX = baseX + length; // 윗줄 끝으로 이동 (픽셀 정확도는 WM_PAINT에서 재계산)
                // [수정 1 적용] saveY를 반영해서 올바른 Y 좌표 계산
                posY = baseY + saveY + line * lineHeight;
            }
        }
    }
}

COLORREF rndColor() {
    return RGB(ucd(gen), ucd(gen), ucd(gen));
}

COLORREF changeColor(HDC hDC, COLORREF color) {
    return SetTextColor(hDC, color);
}

// [수정 3] 텍스트 블록의 최하단 Y 좌표를 계산하는 헬퍼 함수 추가
// 기존 문제: 경계 체크를 WM_CHAR, WM_KEYDOWN 각각 다른 방식으로 계산해서 불일치 발생
//           WM_CHAR  → baseY + saveY + (saveY + lineHeight) + lineCnt * lineHeight (잘못된 중복 누적)
//           WM_KEYDOWN → baseY + saveY + lineCnt * size.cy (size.cy는 폰트마다 달라 불안정)
// 수정 방향: 한 함수로 통일 → "현재 마지막 줄의 아랫면 Y" = baseY + saveY + lineCnt줄 + 1줄 높이
//           이 값이 rect.bottom을 넘으면 화면 밖이라고 판단
int getBottomY(int lineCnt, int saveY) {
    return baseY + saveY + lineCnt * lineHeight + lineHeight;
    //     ↑시작점  ↑엔터누적  ↑줄번호만큼 내려감      ↑현재줄 높이 포함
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
        lpszClass, lpszWindowName,
        WS_OVERLAPPEDWINDOW,
        100, 100, 800, 600,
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
    SIZE size{};
    static COLORREF textColor;
    static TCHAR str[maxLine][maxLength];
    static int lineCnt;
    static int lengthCnt;
    static int currentX;
    static int currentY;
    static int saveY;
    static bool bottomflag;

    switch (msg) {
    case WM_CREATE: {
        CreateCaret(hWnd, NULL, 5, 15);
        ShowCaret(hWnd);
        baseX = uidX(gen);
        baseY = uidY(gen);
        textColor = rndColor();
        lineCnt = 0;
        lengthCnt = 0;
        saveY = 0;
        bottomflag = false;
        currentX = baseX;
        currentY = baseY;

        for (int i = 0; i < maxLine; ++i)
            for (int j = 0; j < maxLength; ++j)
                str[i][j] = '\0';
        break;
    }

    case WM_CHAR: {
        if (bottomflag) break; // 경계 도달 시 입력 차단
        if (!('A' <= wParam && wParam <= 'Z') && !('a' <= wParam && wParam <= 'z')) break;

        GetClientRect(hWnd, &rect);

        if (lengthCnt < maxLength - 1) {
            // ── 현재 줄에 아직 공간이 있는 경우 ──

            // [수정 4] 문자를 추가하기 전에 경계를 먼저 체크
            // 기존 문제: 문자를 str에 넣은 뒤 경계를 체크했기 때문에
            //            경계를 넘어선 문자가 배열엔 들어가 있는데 화면엔 안 그려지는 불일치 발생
            // 수정 방향: 추가 전 getBottomY()로 현재 줄 하단이 화면 안인지 먼저 확인
            //            넘으면 bottomflag = true로 세우고 str에는 아무것도 넣지 않음
            int bottomY = getBottomY(lineCnt, saveY);
            if (bottomY > rect.bottom) {
                bottomflag = true;
                break;
            }
            str[lineCnt][lengthCnt] = (TCHAR)wParam;
            ++lengthCnt;
            str[lineCnt][lengthCnt] = '\0'; // 문자열 끝 보장
        }
        else {
            // ── 현재 줄이 꽉 찬 경우: 다음 줄로 자동 넘김 ──

            // [수정 5] maxLine 초과 방지 조건 추가
            // 기존 문제: lineCnt가 maxLine-1인 상태에서 줄 넘김 시
            //            str[maxLine][...] 에 접근 → 배열 범위 초과(버퍼 오버플로) 발생
            // 수정 방향: lineCnt+1이 maxLine 이상이면 더 이상 줄을 추가하지 않고 차단
            if (lineCnt + 1 >= maxLine) {
                bottomflag = true;
                break;
            }

            // [수정 4 적용] 줄 넘김 후의 위치도 화면 안인지 미리 체크
            // lineCnt+1 줄의 하단이 rect.bottom을 넘으면 넘기지 않음
            int nextBottomY = getBottomY(lineCnt + 1, saveY);
            if (nextBottomY > rect.bottom) {
                bottomflag = true;
                break;
            }
            ++lineCnt;
            lengthCnt = 0;
            str[lineCnt][lengthCnt] = (TCHAR)wParam;
            ++lengthCnt;
            str[lineCnt][lengthCnt] = '\0';
        }
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    }

    case WM_KEYDOWN: {
        GetClientRect(hWnd, &rect);

        if (wParam == VK_RETURN) {
            // [수정 6] 엔터 키: 문단 전체를 정확히 한 줄 높이만큼 아래로 이동
            // 기존 문제: saveY += size.cy 를 사용했는데
            //            size.cy는 GetTextExtentPoint32W()의 결과(폰트 높이)로
            //            텍스트가 없거나 폰트가 다르면 0이나 엉뚱한 값이 나올 수 있었음
            //            또한 엔터를 누를 때마다 saveY에 불규칙하게 누적되어
            //            문단 전체가 얼마나 이동했는지 추적이 어려웠음
            // 수정 방향: 고정값 lineHeight를 더함 → 항상 일정한 간격으로 이동
            //            이동 후 getBottomY()로 블록 최하단이 화면 안인지 미리 검사
            int newSaveY = saveY + lineHeight;
            int newBottomY = getBottomY(lineCnt, newSaveY);

            if (newBottomY <= rect.bottom) {
                // 이동해도 화면 안에 들어오면 saveY 업데이트
                saveY = newSaveY;
                bottomflag = false; // 다시 입력 가능 상태로
            }
            else {
                // 이동하면 화면 밖으로 나가면 이동 자체를 막음
                bottomflag = true;
            }
            InvalidateRect(hWnd, NULL, TRUE);
        }
        else if (wParam == VK_BACK) {
            // [수정 1 적용] saveY를 backSpace에 전달
            backSpace(str, lineCnt, lengthCnt, currentX, currentY, saveY);

            // 백스페이스 후 경계 재확인: 문자가 줄었으니 다시 입력 가능할 수 있음
            int bottomY = getBottomY(lineCnt, saveY);
            if (bottomY <= rect.bottom)
                bottomflag = false;

            InvalidateRect(hWnd, NULL, TRUE);
        }
        else if (wParam == VK_ESCAPE) {
            DestroyWindow(hWnd);
        }
        break;
    }

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);
        changeColor(hDC, textColor);

        // 현재 줄의 텍스트 너비를 픽셀 단위로 측정 → 캐럿 X 위치 계산에 사용
        GetTextExtentPoint32W(hDC, str[lineCnt], lstrlen(str[lineCnt]), &size);

        // 캐럿을 현재 줄 끝에 배치
        // currentX: baseX(시작점) + 현재 줄 텍스트 너비
        // currentY: baseY(시작점) + saveY(엔터 누적) + 현재 줄 번호 * 줄 높이
        currentX = baseX + size.cx;
        currentY = baseY + saveY + lineCnt * lineHeight;
        SetCaretPos(currentX, currentY);

        // 0번 줄부터 현재 줄까지 순서대로 출력
        // 각 줄의 Y위치 = baseY + saveY + (줄번호 * 줄높이)
        for (int i = 0; i <= lineCnt; ++i) {
            TextOut(hDC,
                baseX,
                baseY + saveY + i * lineHeight,
                str[i],
                lstrlen(str[i]));
        }

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY: {
        HideCaret(hWnd);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}