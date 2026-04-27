#include <windows.h>
#include <vector>
#include <random>
#include <algorithm>

using namespace std;

const int bSize = 30;
const int itemCnt = 60;

HINSTANCE g_hInst;
LPCTSTR lpszClass = L"My Window Class";
LPCTSTR lpszWindowName = L"WindowProgramming 3-4";

random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> uip(0, bSize - 1);

COLORREF itemColors[4] = {
    RGB(220, 50,  50),
    RGB(50,  50,  220),
    RGB(50,  180, 50),
    RGB(220, 200, 0)
};

struct TailPiece {
    int dx{};
    int dy{};
    int colorIdx{};
};

struct Player {
    int hx{};
    int hy{};
    vector<TailPiece> tail;
};

struct Item {
    int x{};
    int y{};
    int colorIdx{};
    bool active{};
};

struct Board {
    int cellSize{};
};

static Board  board{};
static Player player{};
static Item   items[itemCnt]{};
static bool   gameStarted = false;

int FindItem(int x, int y) {
    for (int i = 0; i < itemCnt; ++i) {
        if (items[i].active && items[i].x == x && items[i].y == y) {
            return i;
        }
    }
    return -1;
}

bool IsTailCell(int x, int y) {
    for (int i = 0; i < (int)player.tail.size(); ++i) {
        int wx = player.hx + player.tail[i].dx;
        int wy = player.hy + player.tail[i].dy;
        if (wx == x && wy == y) {
            return true;
        }
    }
    return false;
}

bool IsAnyPartOnBottom() {
    if (player.hy >= bSize - 1) {
        return true;
    }

    for (int i = 0; i < (int)player.tail.size(); ++i) {
        int wy = player.hy + player.tail[i].dy;
        if (wy >= bSize - 1) {
            return true;
        }
    }
    return false;
}

bool CanRotateTailCW() {
    for (int i = 0; i < (int)player.tail.size(); ++i) {
        int ndx = -player.tail[i].dy;
        int ndy = player.tail[i].dx;

        int wx = player.hx + ndx;
        int wy = player.hy + ndy;

        if (wx < 0 || wx >= bSize || wy < 0 || wy >= bSize) {
            return false;
        }
    }
    return true;
}

void SpawnHead() {
    player.hx = bSize / 2;
    player.hy = 0;
    player.tail.clear();

    int idx = FindItem(player.hx, player.hy);
    if (idx != -1) {
        items[idx].active = false;
    }
}

void StartGame() {
    uniform_int_distribution<int> uiColor(0, 3);

    for (int i = 0; i < itemCnt; ++i) {
        items[i].x = uip(gen);
        items[i].y = uip(gen);
        items[i].colorIdx = uiColor(gen);
        items[i].active = true;
    }

    SpawnHead();
    gameStarted = true;
}

void CheckCollect(int growWorldX, int growWorldY) {
    int idx = FindItem(player.hx, player.hy);
    if (idx == -1) return;

    TailPiece tp;
    tp.dx = growWorldX - player.hx;
    tp.dy = growWorldY - player.hy;
    tp.colorIdx = items[idx].colorIdx;

    player.tail.push_back(tp);
    items[idx].active = false;
}

void MoveHead(int newHx, int newHy) {
    if (newHx < 0 || newHx >= bSize || newHy < 0 || newHy >= bSize) return;

    int oldHx = player.hx;
    int oldHy = player.hy;

    vector<int> oldTailWx(player.tail.size());
    vector<int> oldTailWy(player.tail.size());

    for (int i = 0; i < (int)player.tail.size(); ++i) {
        oldTailWx[i] = player.hx + player.tail[i].dx;
        oldTailWy[i] = player.hy + player.tail[i].dy;
    }

    int growWorldX = oldHx;
    int growWorldY = oldHy;

    if (!player.tail.empty()) {
        growWorldX = oldTailWx.back();
        growWorldY = oldTailWy.back();
    }

    player.hx = newHx;
    player.hy = newHy;

    if (!player.tail.empty()) {
        player.tail[0].dx = oldHx - player.hx;
        player.tail[0].dy = oldHy - player.hy;

        for (int i = 1; i < (int)player.tail.size(); ++i) {
            player.tail[i].dx = oldTailWx[i - 1] - player.hx;
            player.tail[i].dy = oldTailWy[i - 1] - player.hy;
        }
    }

    CheckCollect(growWorldX, growWorldY);
}

void TimerStep() {
    MoveHead(player.hx, player.hy + 1);

    if (IsAnyPartOnBottom()) {
        SpawnHead();
    }
}

void RotateTailCW() {
    if (!CanRotateTailCW()) return;

    for (int i = 0; i < (int)player.tail.size(); ++i) {
        int ndx = -player.tail[i].dy;
        int ndy = player.tail[i].dx;
        player.tail[i].dx = ndx;
        player.tail[i].dy = ndy;
    }
}

void DrawRect(HDC hDC, int col, int row, COLORREF color) {
    HBRUSH hBrush = CreateSolidBrush(color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

    Rectangle(hDC,
        col * board.cellSize, row * board.cellSize,
        (col + 1) * board.cellSize, (row + 1) * board.cellSize);

    SelectObject(hDC, oldBrush);
    DeleteObject(hBrush);
}

void DrawCircle(HDC hDC, int col, int row, COLORREF color) {
    HBRUSH hBrush = CreateSolidBrush(color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hBrush);

    Ellipse(hDC,
        col * board.cellSize, row * board.cellSize,
        (col + 1) * board.cellSize, (row + 1) * board.cellSize);

    SelectObject(hDC, oldBrush);
    DeleteObject(hBrush);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    HDC hDC;
    PAINTSTRUCT ps;

    switch (msg) {
    case WM_CREATE: {
        RECT rt{};
        GetClientRect(hWnd, &rt);
        board.cellSize = min(rt.right - rt.left, rt.bottom - rt.top) / bSize;
        SetTimer(hWnd, 1, 300, NULL);
        break;
    }

    case WM_SIZE: {
        RECT rt{};
        GetClientRect(hWnd, &rt);
        board.cellSize = min(rt.right - rt.left, rt.bottom - rt.top) / bSize;
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    }

    case WM_CHAR: {
        switch (wParam) {
        case 's':
        case 'r':
            StartGame();
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case 'q':
            PostQuitMessage(0);
            return 0;
        }
        break;
    }

    case WM_KEYDOWN: {
        if (!gameStarted) break;

        switch (wParam) {
        case VK_LEFT:
            MoveHead(player.hx - 1, player.hy);
            if (IsAnyPartOnBottom()) SpawnHead();
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case VK_RIGHT:
            MoveHead(player.hx + 1, player.hy);
            if (IsAnyPartOnBottom()) SpawnHead();
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case VK_UP:
            MoveHead(player.hx, player.hy - 1);
            if (IsAnyPartOnBottom()) SpawnHead();
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case VK_DOWN:
            MoveHead(player.hx, player.hy + 1);
            if (IsAnyPartOnBottom()) SpawnHead();
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case VK_RETURN:
            RotateTailCW();
            if (IsAnyPartOnBottom()) SpawnHead();
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        }
        break;
    }

    case WM_TIMER: {
        if (gameStarted) {
            TimerStep();
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        if (!gameStarted) break;

        int col = LOWORD(lParam) / board.cellSize;
        int row = HIWORD(lParam) / board.cellSize;

        if (col >= 0 && col < bSize && row >= 0 && row < bSize) {
            if (col == player.hx && row == player.hy) break;
            if (IsTailCell(col, row)) break;
            if (FindItem(col, row) != -1) break;

            uniform_int_distribution<int> uiColor(0, 3);

            for (int i = 0; i < itemCnt; ++i) {
                if (!items[i].active) {
                    items[i].x = col;
                    items[i].y = row;
                    items[i].colorIdx = uiColor(gen);
                    items[i].active = true;
                    break;
                }
            }

            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    }

    case WM_RBUTTONDOWN: {
        if (!gameStarted) break;

        int col = LOWORD(lParam) / board.cellSize;
        int row = HIWORD(lParam) / board.cellSize;

        if (col >= 0 && col < bSize && row >= 0 && row < bSize) {
            int idx = FindItem(col, row);
            if (idx != -1) {
                items[idx].active = false;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;
    }

    case WM_PAINT: {
        hDC = BeginPaint(hWnd, &ps);

        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(210, 210, 210));
        HPEN oldPen = (HPEN)SelectObject(hDC, hPen);
        HBRUSH hWBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, hWBrush);

        for (int r = 0; r < bSize; ++r) {
            for (int c = 0; c < bSize; ++c) {
                Rectangle(hDC,
                    c * board.cellSize, r * board.cellSize,
                    (c + 1) * board.cellSize, (r + 1) * board.cellSize);
            }
        }

        SelectObject(hDC, oldPen);
        SelectObject(hDC, oldBrush);
        DeleteObject(hPen);

        if (!gameStarted) {
            RECT rt{};
            GetClientRect(hWnd, &rt);
            DrawTextW(hDC, L"Press 's' to start", -1, &rt,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            EndPaint(hWnd, &ps);
            break;
        }

        for (int i = 0; i < itemCnt; ++i) {
            if (!items[i].active) continue;
            DrawRect(hDC, items[i].x, items[i].y, itemColors[items[i].colorIdx]);
        }

        for (int i = 0; i < (int)player.tail.size(); ++i) {
            int wx = player.hx + player.tail[i].dx;
            int wy = player.hy + player.tail[i].dy;

            if (wx < 0 || wx >= bSize || wy < 0 || wy >= bSize) continue;

            int ci = player.tail[i].colorIdx;
            COLORREF color = (ci >= 0 && ci < 4) ? itemColors[ci] : RGB(150, 150, 150);
            DrawRect(hDC, wx, wy, color);
        }

        DrawCircle(hDC, player.hx, player.hy, RGB(180, 180, 180));

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        KillTimer(hWnd, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpszCmdParam, int nCmdShow)
{
    HWND hWnd;
    MSG  Message;
    WNDCLASSEX WndClass = {};

    g_hInst = hInstance;

    WndClass.cbSize = sizeof(WndClass);
    WndClass.style = CS_HREDRAW | CS_VREDRAW;
    WndClass.lpfnWndProc = WndProc;
    WndClass.hInstance = hInstance;
    WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    WndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    WndClass.lpszClassName = lpszClass;
    WndClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    RegisterClassEx(&WndClass);

    hWnd = CreateWindow(
        lpszClass, lpszWindowName,
        WS_OVERLAPPEDWINDOW,
        100, 100, 700, 700,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    while (GetMessage(&Message, 0, 0, 0)) {
        TranslateMessage(&Message);
        DispatchMessage(&Message);
    }

    return 0;
}
