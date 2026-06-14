// △time  -> 값 * 현재 시간 을 해줘서 어떤 환경에서도 같은 상황으로 구동되게
// bgm, 효과음 Scene같은 곳에 fmod의 채널을 넣어줌


#include <windows.h>
#include <atlimage.h>
#include <gdiplus.h>
#include "Game.h"

#pragma comment(lib, "Gdiplus.lib")

using namespace std;

// ===============================
// 전역 변수
// ===============================
HINSTANCE g_hInst;
LPCTSTR lpszClass = L"TermProject";
LPCTSTR lpszWindowName = L"Library of Babel";
Game g_game;
HDC g_hMemDC = NULL;
HBITMAP g_hBitmap = NULL;
HBITMAP g_hOldBitmap = NULL;
HBRUSH g_hBackBrush = NULL;
HFONT g_hGameFont = NULL;
HFONT g_hOldFont = NULL;
RECT g_clientRect = {};
Gdiplus::Bitmap* g_defaultCursorBitmap = nullptr;
Gdiplus::Bitmap* g_clickCursorBitmap = nullptr;
POINT g_mousePosition = {};
bool g_isMouseDown = false;
ULONG_PTR g_gdiplusToken = 0;

// ===============================
// 함수 선언
// ===============================
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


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
        Gdiplus::GdiplusStartupInput gdiplusStartupInput;
        Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusStartupInput, nullptr);
        g_game.Init(hWnd);
        ShowCursor(FALSE);

        AddFontResourceEx(
            L"Asset\\font\\Arita_Buri_KR\\Arita Buri KR\\AritaBuriKR-Medium.ttf",
            FR_PRIVATE,
            0
        );
        g_defaultCursorBitmap = Gdiplus::Bitmap::FromFile(L"Asset\\MouseCursor1.png");
        g_clickCursorBitmap = Gdiplus::Bitmap::FromFile(L"Asset\\MouseCursor3.png");
        GetCursorPos(&g_mousePosition);
        ScreenToClient(hWnd, &g_mousePosition);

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

        g_hGameFont = CreateFont(
            22, 0, 0, 0,
            FW_SEMIBOLD,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            L"Arita Buri KR"
        );
        if (g_hGameFont != NULL)
        {
            g_hOldFont = (HFONT)SelectObject(g_hMemDC, g_hGameFont);
        }

        ReleaseDC(hWnd, hDC);
        break;
    }
    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        SetCapture(hWnd);
        g_mousePosition = { x, y };
        g_isMouseDown = true;
        g_game.OnMouseDown(x, y);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_LBUTTONUP:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        g_mousePosition = { x, y };
        g_isMouseDown = false;
        g_game.OnMouseUp(x, y);
        ReleaseCapture();
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_RBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        g_mousePosition = { x, y };
        g_game.OnRightMouseDown(x, y);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        g_mousePosition = { x, y };
        g_game.OnMouseMove(x, y);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
    {
        g_game.OnKeyDown(wParam);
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
        ShowCursor(TRUE);
        g_game.Finish();

        if (g_hMemDC != NULL && g_hOldFont != NULL)
        {
            SelectObject(g_hMemDC, g_hOldFont);
            g_hOldFont = NULL;
        }

        if (g_hGameFont != NULL)
        {
            DeleteObject(g_hGameFont);
            g_hGameFont = NULL;
        }

        RemoveFontResourceEx(
            L"Asset\\font\\Arita_Buri_KR\\Arita Buri KR\\AritaBuriKR-Medium.ttf",
            FR_PRIVATE,
            0
        );

        delete g_defaultCursorBitmap;
        g_defaultCursorBitmap = nullptr;
        delete g_clickCursorBitmap;
        g_clickCursorBitmap = nullptr;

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

        if (g_gdiplusToken != 0)
        {
            Gdiplus::GdiplusShutdown(g_gdiplusToken);
            g_gdiplusToken = 0;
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
    WndClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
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
        100, 100,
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

            g_game.Update(deltaTime);

            FillRect(g_hMemDC, &g_clientRect, g_hBackBrush);
            g_game.Render(g_hMemDC);

            Gdiplus::Bitmap* cursorBitmap =
                g_isMouseDown ? g_clickCursorBitmap : g_defaultCursorBitmap;
            if (cursorBitmap != nullptr &&
                cursorBitmap->GetLastStatus() == Gdiplus::Ok &&
                cursorBitmap->GetWidth() > 0 &&
                cursorBitmap->GetHeight() > 0)
            {
                constexpr int cursorSize = 64;
                constexpr int cursorHotspotX = 4;
                constexpr int cursorHotspotY = 4;
                Gdiplus::Graphics cursorGraphics(g_hMemDC);
                cursorGraphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
                cursorGraphics.SetCompositingQuality(
                    Gdiplus::CompositingQualityHighQuality);
                cursorGraphics.SetInterpolationMode(
                    Gdiplus::InterpolationModeNearestNeighbor);
                cursorGraphics.DrawImage(
                    cursorBitmap,
                    Gdiplus::Rect(
                        g_mousePosition.x - cursorHotspotX,
                        g_mousePosition.y - cursorHotspotY,
                        cursorSize,
                        cursorSize));
            }

            InvalidateRect(hWnd, NULL, FALSE);
        }
        else
        {
            DeltaTime remainingTime = targetFrameTime - deltaTime;
            if (remainingTime > 0.002f)
            {
                std::this_thread::sleep_for(
                    std::chrono::duration<DeltaTime>(remainingTime - 0.001f));
            }
            else
            {
                std::this_thread::yield();
            }
        }
    }

    return (int)Message.wParam;
}
