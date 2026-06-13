// △time  -> 값 * 현재 시간 을 해줘서 어떤 환경에서도 같은 상황으로 구동되게
// bgm, 효과음 Scene같은 곳에 fmod의 채널을 넣어줌
// 충돌처리에는 aabb obb 가 있다 근데 aabb를 쓰자 그냥


#include <windows.h>
#include "Application.h"


using namespace std;

// ===============================
// 전역 변수
// ===============================
HINSTANCE g_hInst;
LPCTSTR lpszClass = L"TermProject";
LPCTSTR lpszWindowName = L"Library of Ruina";
Application g_app;
HDC g_hMemDC = NULL;
HBITMAP g_hBitmap = NULL;
HBITMAP g_hOldBitmap = NULL;
HBRUSH g_hBackBrush = NULL;
RECT g_clientRect = {};
int g_mouseX = 0;
int g_mouseY = 0;

// ===============================
// 함수 선언
// ===============================
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
void DrawMousePosition(HDC hDC);

// 임시 디버그용 (F1 눌렀을 때 마우스의 위치 및 캐릭터의 위치 표시됨)
void DrawDebugRect(HDC hDC, const RECT& rt)
{
    HPEN redPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    HBRUSH nullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);

    HPEN oldPen = (HPEN)SelectObject(hDC, redPen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, nullBrush);

    Rectangle(hDC, rt.left, rt.top, rt.right, rt.bottom);

    SelectObject(hDC, oldBrush);
    SelectObject(hDC, oldPen);

    DeleteObject(redPen);
}

void DrawMousePosition(HDC hDC)
{
    TCHAR currentXY[100]{};
    wsprintf(currentXY, L"X: %d, Y: %d", g_mouseX, g_mouseY);

    int oldBkMode = SetBkMode(hDC, TRANSPARENT);
    COLORREF oldTextColor = SetTextColor(hDC, RGB(255, 255, 255));
    TextOut(hDC, 10, 10, currentXY, lstrlen(currentXY));
    SetTextColor(hDC, oldTextColor);
    SetBkMode(hDC, oldBkMode);
}


// ===============================
// 윈도우 프로시저
// ===============================
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HDC hDC;
    PAINTSTRUCT ps;

    switch (msg)
    {
    case WM_CREATE:
    {
        g_app.Init(hWnd);

        HDC hDC = GetDC(hWnd);
        GetClientRect(hWnd, &g_clientRect);

        g_hMemDC = CreateCompatibleDC(hDC);
        g_hBitmap = CreateCompatibleBitmap(
            hDC,
            g_clientRect.right - g_clientRect.left,
            g_clientRect.bottom - g_clientRect.top
        );
        g_hOldBitmap = (HBITMAP)SelectObject(g_hMemDC, g_hBitmap);
        g_hBackBrush = CreateSolidBrush(RGB(255, 255, 255));
        FillRect(g_hMemDC, &g_clientRect, g_hBackBrush);

        ReleaseDC(hWnd, hDC);
        break;
    }
    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        SetCapture(hWnd);
        g_app.OnMouseDown(x, y);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_LBUTTONUP:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        g_app.OnMouseUp(x, y);
        ReleaseCapture();
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);

        g_mouseX = x;
        g_mouseY = y;

        g_app.OnMouseMove(x, y);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
    {
        g_app.OnKeyDown(wParam);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_PAINT:
    {
        hDC = BeginPaint(hWnd, &ps);

        // 메모리 DC 내용을 실제 화면에 복사
        BitBlt(
            hDC,
            0, 0,
            g_clientRect.right - g_clientRect.left,
            g_clientRect.bottom - g_clientRect.top,
            g_hMemDC,
            0, 0,
            SRCCOPY
        );

        EndPaint(hWnd, &ps);
        break;
    }
    case WM_DESTROY:
    {
        if (g_hMemDC != NULL && g_hOldBitmap != NULL)
        {
            SelectObject(g_hMemDC, g_hOldBitmap);
            g_hOldBitmap = NULL;
        }

        if (g_hBitmap != NULL)
        {
            DeleteObject(g_hBitmap);
            g_hBitmap = NULL;
        }

        if (g_hBackBrush != NULL)
        {
            DeleteObject(g_hBackBrush);
            g_hBackBrush = NULL;
        }

        if (g_hMemDC != NULL)
        {
            DeleteDC(g_hMemDC);
            g_hMemDC = NULL;
        }

        PostQuitMessage(0);
        break;
    }

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }

    return 0;
}


// ===============================
// WinMain
// ===============================
int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpszCmdParam,
    int nCmdShow
)
{
    HWND hWnd;
    MSG Message = {};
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
    WndClass.lpszClassName = lpszClass;

    RegisterClassEx(&WndClass);

    const int clientWidth = 1920;
    const int clientHeight = 1080;
    RECT windowRect = { 0, 0, clientWidth, clientHeight };
    AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, FALSE);

    int windowWidth = windowRect.right - windowRect.left;
    int windowHeight = windowRect.bottom - windowRect.top;

    hWnd = CreateWindow(
        lpszClass,
        lpszWindowName,
        WS_OVERLAPPEDWINDOW,
        0, 0,
        windowWidth, windowHeight,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    bool isRunning = true;
    const DeltaTime targetFPS = 60.0f;
    const DeltaTime targetFrameTime = 1.0f / targetFPS;
    GameClock::time_point prevTime = GameClock::now();

    while (isRunning)
    {
        while (PeekMessage(&Message, NULL, 0, 0, PM_REMOVE))
        {
            if (Message.message == WM_QUIT)
            {
                isRunning = false;
                break;
            }

            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }

        if (!isRunning)
        {
            break;
        }

        GameClock::time_point currentTime = GameClock::now();
        std::chrono::duration<DeltaTime> elapsedTime = currentTime - prevTime;
        DeltaTime deltaTime = elapsedTime.count();

        if (deltaTime >= targetFrameTime)
        {
            prevTime = currentTime;

            g_app.Update(deltaTime);

            FillRect(g_hMemDC, &g_clientRect, g_hBackBrush);
            g_app.Render(g_hMemDC);
            DrawMousePosition(g_hMemDC);

            InvalidateRect(hWnd, NULL, FALSE);
        }
        else
        {
            std::chrono::duration<DeltaTime> sleepTime(targetFrameTime - deltaTime);
            std::this_thread::sleep_for(sleepTime);
        }
    }

    return (int)Message.wParam;
}
