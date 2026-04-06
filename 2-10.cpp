#include <windows.h>
#include <cstdlib>
#include <ctime>

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"Practice 2-10";

const int REGION_COUNT = 3;
const int MAX_ITEMS = 20;

// 각 도형 하나의 정보
struct ItemInfo {
    int x1, y1, x2, y2;   // 도형을 그릴 영역
    int number;           // 도형 안에 출력할 숫자
    COLORREF color;       // 도형 색
};

// 각 영역 정보
struct RegionInfo {
    RECT rc;                  // 영역 좌표
    int shapeKind;            // 0: 삼각형, 1: 사각형, 2: 원
    int itemCount;            // 이 영역에 출력할 도형 개수
    ItemInfo item[MAX_ITEMS];
};

RegionInfo g_region[REGION_COUNT];

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdParam, int nCmdShow)
{
    HWND hWnd;
    MSG Message;
    WNDCLASSEX WndClass = {};

    g_hInst = hInstance;
    srand((unsigned int)time(NULL));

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
        100, 100, 900, 700,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }

    return (int)Message.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HDC hDC;
    PAINTSTRUCT ps;

    static RECT bigRect;
    static int midX;
    static int midY;

    switch (msg) {
    case WM_CREATE:
    {
        // 큰 직사각형
        bigRect.left = 80;
        bigRect.top = 80;
        bigRect.right = 760;
        bigRect.bottom = 560;

        // 직선 2개 위치
        midX = (bigRect.left + bigRect.right) / 2;
        midY = (bigRect.top + bigRect.bottom) / 2;

        // 영역 0 : 왼쪽 전체
        g_region[0].rc.left = bigRect.left;
        g_region[0].rc.top = bigRect.top;
        g_region[0].rc.right = midX;
        g_region[0].rc.bottom = bigRect.bottom;

        // 영역 1 : 오른쪽 위
        g_region[1].rc.left = midX;
        g_region[1].rc.top = bigRect.top;
        g_region[1].rc.right = bigRect.right;
        g_region[1].rc.bottom = midY;

        // 영역 2 : 오른쪽 아래
        g_region[2].rc.left = midX;
        g_region[2].rc.top = midY;
        g_region[2].rc.right = bigRect.right;
        g_region[2].rc.bottom = bigRect.bottom;

        // 처음 생성
        for (int r = 0; r < REGION_COUNT; ++r) {
            // 핵심:
            // 한 영역에는 도형 종류를 1개만 랜덤으로 정함
            // 즉 어떤 영역은 삼각형만, 어떤 영역은 사각형만, 어떤 영역은 원만 출력
            g_region[r].shapeKind = rand() % 3;
            g_region[r].itemCount = rand() % 5 + 3;   // 3~7개

            if (g_region[r].itemCount > MAX_ITEMS) {
                g_region[r].itemCount = MAX_ITEMS;
            }

            for (int i = 0; i < g_region[r].itemCount; ++i) {
                int w = rand() % 50 + 25;
                int h = rand() % 50 + 25;

                // 원은 보기 좋게 정사각형 영역에 맞춤
                if (g_region[r].shapeKind == 2) {
                    h = w;
                }

                int regionW = g_region[r].rc.right - g_region[r].rc.left;
                int regionH = g_region[r].rc.bottom - g_region[r].rc.top;

                if (w > regionW - 20) w = regionW - 20;
                if (h > regionH - 20) h = regionH - 20;

                int x = g_region[r].rc.left + 10;
                int y = g_region[r].rc.top + 10;

                if (regionW - w - 20 > 0) {
                    x = rand() % (regionW - w - 20) + g_region[r].rc.left + 10;
                }

                if (regionH - h - 20 > 0) {
                    y = rand() % (regionH - h - 20) + g_region[r].rc.top + 10;
                }

                g_region[r].item[i].x1 = x;
                g_region[r].item[i].y1 = y;
                g_region[r].item[i].x2 = x + w;
                g_region[r].item[i].y2 = y + h;
                g_region[r].item[i].number = rand() % 100;
                g_region[r].item[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
            }
        }
        return 0;
    }

    case WM_KEYDOWN:
    {
        if (wParam == VK_RETURN) {
            // 0: 삼각형, 1: 사각형, 2: 원
            // 엔터를 누를 때마다 3개 도형을 섞어서
            // 각 영역에 하나씩만 배정
            int shapeOrder[3] = { 0, 1, 2 };

            // 간단한 셔플
            for (int i = 0; i < 3; ++i) {
                int j = rand() % 3;
                int temp = shapeOrder[i];
                shapeOrder[i] = shapeOrder[j];
                shapeOrder[j] = temp;
            }

            // 전체 영역 다시 랜덤 생성
            for (int r = 0; r < REGION_COUNT; ++r) {
                // 각 영역은 서로 다른 도형을 하나씩 가짐
                g_region[r].shapeKind = shapeOrder[r];

                // 각 영역에는 최소 1개 이상 무조건 존재
                g_region[r].itemCount = rand() % 5 + 1;   // 1~5개

                if (g_region[r].itemCount > MAX_ITEMS) {
                    g_region[r].itemCount = MAX_ITEMS;
                }

                for (int i = 0; i < g_region[r].itemCount; ++i) {
                    int w = rand() % 50 + 25;
                    int h = rand() % 50 + 25;

                    // 원은 가로세로를 같게 맞춤
                    if (g_region[r].shapeKind == 2) {
                        h = w;
                    }

                    int regionW = g_region[r].rc.right - g_region[r].rc.left;
                    int regionH = g_region[r].rc.bottom - g_region[r].rc.top;

                    if (w > regionW - 20) w = regionW - 20;
                    if (h > regionH - 20) h = regionH - 20;

                    int x = g_region[r].rc.left + 10;
                    int y = g_region[r].rc.top + 10;

                    if (regionW - w - 20 > 0) {
                        x = rand() % (regionW - w - 20) + g_region[r].rc.left + 10;
                    }

                    if (regionH - h - 20 > 0) {
                        y = rand() % (regionH - h - 20) + g_region[r].rc.top + 10;
                    }

                    g_region[r].item[i].x1 = x;
                    g_region[r].item[i].y1 = y;
                    g_region[r].item[i].x2 = x + w;
                    g_region[r].item[i].y2 = y + h;
                    g_region[r].item[i].number = rand() % 100;
                    g_region[r].item[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
                }
            }

            InvalidateRect(hWnd, NULL, TRUE);
        }
        return 0;
    }

    case WM_CHAR:
    {
        int target = -1;

        if (wParam == '1') target = 0;
        else if (wParam == '2') target = 1;
        else if (wParam == '3') target = 2;

        if (target != -1) {
            // 해당 영역만 다시 랜덤 생성
            g_region[target].shapeKind = rand() % 3;
            g_region[target].itemCount = rand() % 5 + 3;

            if (g_region[target].itemCount > MAX_ITEMS) {
                g_region[target].itemCount = MAX_ITEMS;
            }

            for (int i = 0; i < g_region[target].itemCount; ++i) {
                int w = rand() % 50 + 25;
                int h = rand() % 50 + 25;

                if (g_region[target].shapeKind == 2) {
                    h = w;
                }

                int regionW = g_region[target].rc.right - g_region[target].rc.left;
                int regionH = g_region[target].rc.bottom - g_region[target].rc.top;

                if (w > regionW - 20) w = regionW - 20;
                if (h > regionH - 20) h = regionH - 20;

                int x = g_region[target].rc.left + 10;
                int y = g_region[target].rc.top + 10;

                if (regionW - w - 20 > 0) {
                    x = rand() % (regionW - w - 20) + g_region[target].rc.left + 10;
                }

                if (regionH - h - 20 > 0) {
                    y = rand() % (regionH - h - 20) + g_region[target].rc.top + 10;
                }

                g_region[target].item[i].x1 = x;
                g_region[target].item[i].y1 = y;
                g_region[target].item[i].x2 = x + w;
                g_region[target].item[i].y2 = y + h;
                g_region[target].item[i].number = rand() % 100;
                g_region[target].item[i].color = RGB(rand() % 256, rand() % 256, rand() % 256);
            }

            InvalidateRect(hWnd, NULL, TRUE);
        }

        return 0;
    }

    case WM_PAINT:
    {
        hDC = BeginPaint(hWnd, &ps);

        // 큰 직사각형
        Rectangle(hDC, bigRect.left, bigRect.top, bigRect.right, bigRect.bottom);

        // 세로선 1개
        MoveToEx(hDC, midX, bigRect.top, NULL);
        LineTo(hDC, midX, bigRect.bottom);

        // 가로선 1개
        MoveToEx(hDC, midX, midY, NULL);
        LineTo(hDC, bigRect.right, midY);

        for (int r = 0; r < REGION_COUNT; ++r) {
            for (int i = 0; i < g_region[r].itemCount; ++i) {
                HPEN hPen = CreatePen(PS_SOLID, 2, g_region[r].item[i].color);
                HBRUSH hBrush = CreateSolidBrush(g_region[r].item[i].color);

                HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

                // 이 영역이 삼각형 영역이면 그 영역의 도형은 전부 삼각형
                if (g_region[r].shapeKind == 0) {
                    POINT pt[3];
                    pt[0].x = (g_region[r].item[i].x1 + g_region[r].item[i].x2) / 2;
                    pt[0].y = g_region[r].item[i].y1;
                    pt[1].x = g_region[r].item[i].x1;
                    pt[1].y = g_region[r].item[i].y2;
                    pt[2].x = g_region[r].item[i].x2;
                    pt[2].y = g_region[r].item[i].y2;
                    Polygon(hDC, pt, 3);
                }
                // 이 영역이 사각형 영역이면 그 영역의 도형은 전부 사각형
                else if (g_region[r].shapeKind == 1) {
                    Rectangle(hDC,
                        g_region[r].item[i].x1,
                        g_region[r].item[i].y1,
                        g_region[r].item[i].x2,
                        g_region[r].item[i].y2);
                }
                // 이 영역이 원 영역이면 그 영역의 도형은 전부 원
                else {
                    Ellipse(hDC,
                        g_region[r].item[i].x1,
                        g_region[r].item[i].y1,
                        g_region[r].item[i].x2,
                        g_region[r].item[i].y2);
                }

                SelectObject(hDC, oldPen);
                SelectObject(hDC, oldBrush);
                DeleteObject(hPen);
                DeleteObject(hBrush);
            }
        }

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}
