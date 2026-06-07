#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <string>
#include "7-1.h"

#pragma comment(lib, "gdiplus.lib")

namespace
{
	constexpr wchar_t MAIN_CLASS[] = L"Practice71MainWindow";
	constexpr wchar_t IMAGE_CLASS[] = L"Practice71ImageWindow";

	constexpr int WINDOW_WIDTH = 1080;
	constexpr int WINDOW_HEIGHT = 650;
	constexpr int CANVAS_LEFT = 70;
	constexpr int CANVAS_TOP = 105;
	constexpr int CANVAS_RIGHT = 745;
	constexpr int CANVAS_BOTTOM = 515;
	constexpr int CANVAS_WIDTH = CANVAS_RIGHT - CANVAS_LEFT;
	constexpr int CANVAS_HEIGHT = CANVAS_BOTTOM - CANVAS_TOP;
	constexpr int IMAGE_WIDTH = CANVAS_WIDTH;
	constexpr int IMAGE_HEIGHT = CANVAS_HEIGHT;
	constexpr int IMAGE_TOP = 0;
	constexpr int MOVE_STEP = 5;
	constexpr int MAX_IMAGES = 10;

	struct ImageInfo
	{
		const wchar_t* name;
		const wchar_t* fileName;
		HBITMAP bitmap;
	};

	struct ImageWindowData
	{
		HBITMAP bitmap;
	};

	HINSTANCE g_instance = nullptr;
	HWND g_mainWindow = nullptr;
	HWND g_canvasWindow = nullptr;
	HWND g_listBox = nullptr;
	HWND g_orderEdit = nullptr;
	HWND g_statusText = nullptr;
	HWND g_selectButton = nullptr;
	HWND g_clearButton = nullptr;
	HWND g_moveButton = nullptr;
	HWND g_stopButton = nullptr;
	HWND g_completeButton = nullptr;
	HWND g_leftButton = nullptr;
	HWND g_rightButton = nullptr;
	HBITMAP g_leftArrow = nullptr;
	HBITMAP g_rightArrow = nullptr;

	ImageInfo g_images[] = {
		{ L"Cat", L"cat.bmp", nullptr },
		{ L"Fox", L"fox.bmp", nullptr },
		{ L"Chiwawa", L"image\\chiwawa1.png", nullptr },
		{ L"Move Gorani 1", L"image\\MoveGorani1.png", nullptr },
		{ L"Move Gorani 2", L"image\\MoveGorani2.png", nullptr },
		{ L"Packman 1", L"image\\packman1.png", nullptr },
		{ L"Packman 2", L"image\\packman2.png", nullptr },
		{ L"Rotate Gorani 1", L"image\\rotateGorani1.png", nullptr },
		{ L"Rotate Gorani 2", L"image\\rotateGorani2.png", nullptr },
		{ L"Rotate Gorani 3", L"image\\rotateGorani3.png", nullptr },
	};

	std::vector<HWND> g_imageWindows;
	std::vector<int> g_selectedImages;
	int g_chainX = 0;
	bool g_moving = false;
	bool g_completed = false;

	void UpdateOrderEdit();
	void SetStatus(const wchar_t* text);

	HBITMAP LoadBitmapFile(const wchar_t* fileName)
	{
		Gdiplus::Bitmap bitmap(fileName);
		if (bitmap.GetLastStatus() != Gdiplus::Ok)
		{
			return nullptr;
		}

		HBITMAP hBitmap = nullptr;
		bitmap.GetHBITMAP(Gdiplus::Color(255, 255, 255), &hBitmap);
		return hBitmap;
	}

	HBITMAP CreateArrowBitmap(bool pointsRight)
	{
		HDC screenDC = GetDC(nullptr);
		HDC memoryDC = CreateCompatibleDC(screenDC);
		HBITMAP bitmap = CreateCompatibleBitmap(screenDC, 36, 36);
		HBITMAP oldBitmap = static_cast<HBITMAP>(SelectObject(memoryDC, bitmap));

		RECT rect = { 0, 0, 36, 36 };
		FillRect(memoryDC, &rect, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

		POINT points[7];
		if (pointsRight)
		{
			POINT rightPoints[7] = {
				{ 8, 13 }, { 20, 13 }, { 20, 7 }, { 30, 18 },
				{ 20, 29 }, { 20, 23 }, { 8, 23 }
			};
			CopyMemory(points, rightPoints, sizeof(points));
		}
		else
		{
			POINT leftPoints[7] = {
				{ 28, 13 }, { 16, 13 }, { 16, 7 }, { 6, 18 },
				{ 16, 29 }, { 16, 23 }, { 28, 23 }
			};
			CopyMemory(points, leftPoints, sizeof(points));
		}

		HBRUSH arrowBrush = CreateSolidBrush(RGB(30, 30, 30));
		HPEN arrowPen = CreatePen(PS_SOLID, 1, RGB(30, 30, 30));
		HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(memoryDC, arrowBrush));
		HPEN oldPen = static_cast<HPEN>(SelectObject(memoryDC, arrowPen));
		Polygon(memoryDC, points, 7);

		SelectObject(memoryDC, oldPen);
		SelectObject(memoryDC, oldBrush);
		DeleteObject(arrowPen);
		DeleteObject(arrowBrush);
		SelectObject(memoryDC, oldBitmap);
		DeleteDC(memoryDC);
		ReleaseDC(nullptr, screenDC);
		return bitmap;
	}

	void SetControlFont(HWND control)
	{
		SendMessage(control, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
	}

	void UpdateImagePositions()
	{
		for (size_t i = 0; i < g_imageWindows.size(); ++i)
		{
			SetWindowPos(
				g_imageWindows[i],
				nullptr,
				g_chainX + static_cast<int>(i) * IMAGE_WIDTH,
				IMAGE_TOP,
				IMAGE_WIDTH,
				IMAGE_HEIGHT,
				SWP_NOZORDER | SWP_NOACTIVATE
			);
		}
	}

	void ChangeCurrentImage(int direction)
	{
		if (g_imageWindows.empty() || g_completed)
		{
			return;
		}

		const int imageCount = static_cast<int>(sizeof(g_images) / sizeof(g_images[0]));
		int nextImage = (g_selectedImages.back() + direction + imageCount) % imageCount;
		g_selectedImages.back() = nextImage;

		HWND imageWindow = g_imageWindows.back();
		ImageWindowData* data = reinterpret_cast<ImageWindowData*>(
			GetWindowLongPtr(imageWindow, GWLP_USERDATA)
		);
		if (data != nullptr)
		{
			data->bitmap = g_images[nextImage].bitmap;
		}

		SendMessage(g_listBox, LB_SETCURSEL, nextImage, 0);
		UpdateOrderEdit();
		RedrawWindow(
			imageWindow,
			nullptr,
			nullptr,
			RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_FRAME
		);

		SetStatus(direction < 0
			? L"The current child window shows the previous image."
			: L"The current child window shows the next image.");
	}

	void UpdateOrderEdit()
	{
		std::wstring order;
		for (size_t i = 0; i < g_selectedImages.size(); ++i)
		{
			if (!order.empty())
			{
				order += L" -> ";
			}
			order += g_images[g_selectedImages[i]].name;
		}

		if (order.empty())
		{
			order = L"No images selected";
		}
		SetWindowText(g_orderEdit, order.c_str());
	}

	void SetStatus(const wchar_t* text)
	{
		SetWindowText(g_statusText, text);
	}

	void SetCompletedState(bool completed)
	{
		g_completed = completed;
		EnableWindow(g_selectButton, !completed);
		EnableWindow(g_moveButton, completed && !g_imageWindows.empty());
		EnableWindow(g_leftButton, !completed && !g_imageWindows.empty());
		EnableWindow(g_rightButton, !completed && !g_imageWindows.empty());
		EnableWindow(g_completeButton, !completed && !g_imageWindows.empty());
	}

	void StopMoving()
	{
		KillTimer(g_mainWindow, ID_TIMER_MOVE);
		g_moving = false;
		EnableWindow(g_stopButton, FALSE);
		if (g_completed)
		{
			EnableWindow(g_moveButton, !g_imageWindows.empty());
		}
	}

	void ClearImages()
	{
		StopMoving();
		for (HWND imageWindow : g_imageWindows)
		{
			DestroyWindow(imageWindow);
		}
		g_imageWindows.clear();
		g_selectedImages.clear();
		g_chainX = 0;
		SetCompletedState(false);
		EnableWindow(g_moveButton, FALSE);
		EnableWindow(g_leftButton, FALSE);
		EnableWindow(g_rightButton, FALSE);
		EnableWindow(g_completeButton, FALSE);
		UpdateOrderEdit();
		SetStatus(L"Select an image from the list.");
		InvalidateRect(g_mainWindow, nullptr, FALSE);
	}

	void AddSelectedImage()
	{
		if (g_completed)
		{
			return;
		}

		int selected = static_cast<int>(SendMessage(g_listBox, LB_GETCURSEL, 0, 0));
		if (selected == LB_ERR)
		{
			MessageBox(g_mainWindow, L"Choose an image from the list first.", L"Practice 7-1", MB_OK | MB_ICONINFORMATION);
			return;
		}

		if (g_imageWindows.size() >= MAX_IMAGES)
		{
			MessageBox(g_mainWindow, L"Up to 10 images can be connected.", L"Practice 7-1", MB_OK | MB_ICONINFORMATION);
			return;
		}

		ImageWindowData* data = new ImageWindowData{
			g_images[selected].bitmap
		};

		if (!g_imageWindows.empty())
		{
			g_chainX -= IMAGE_WIDTH;
		}

		HWND imageWindow = CreateWindowEx(
			0,
			IMAGE_CLASS,
			L"",
			WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
			g_chainX + static_cast<int>(g_imageWindows.size()) * IMAGE_WIDTH,
			IMAGE_TOP,
			IMAGE_WIDTH,
			IMAGE_HEIGHT,
			g_canvasWindow,
			nullptr,
			g_instance,
			data
		);

		if (imageWindow == nullptr)
		{
			delete data;
			if (!g_imageWindows.empty())
			{
				g_chainX += IMAGE_WIDTH;
			}
			MessageBox(g_mainWindow, L"Could not create the image child window.", L"Practice 7-1", MB_OK | MB_ICONERROR);
			return;
		}

		g_imageWindows.push_back(imageWindow);
		g_selectedImages.push_back(selected);
		UpdateImagePositions();
		UpdateOrderEdit();
		EnableWindow(g_moveButton, FALSE);
		EnableWindow(g_leftButton, TRUE);
		EnableWindow(g_rightButton, TRUE);
		EnableWindow(g_completeButton, TRUE);
		SetStatus(L"The selected image was connected to the right end.");
	}

	LRESULT CALLBACK ImageWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		ImageWindowData* data = reinterpret_cast<ImageWindowData*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

		switch (message)
		{
		case WM_NCCREATE:
		{
			CREATESTRUCT* create = reinterpret_cast<CREATESTRUCT*>(lParam);
			SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
			return TRUE;
		}
		case WM_PAINT:
		{
			PAINTSTRUCT paint = {};
			HDC dc = BeginPaint(hWnd, &paint);
			RECT client = {};
			GetClientRect(hWnd, &client);
			FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

			if (data != nullptr && data->bitmap != nullptr)
			{
				BITMAP bitmapInfo = {};
				GetObject(data->bitmap, sizeof(bitmapInfo), &bitmapInfo);

				HDC bitmapDC = CreateCompatibleDC(dc);
				HBITMAP oldBitmap = static_cast<HBITMAP>(SelectObject(bitmapDC, data->bitmap));
				SetStretchBltMode(dc, HALFTONE);
				StretchBlt(
					dc,
					0,
					0,
					client.right,
					client.bottom,
					bitmapDC,
					0,
					0,
					bitmapInfo.bmWidth,
					bitmapInfo.bmHeight,
					SRCCOPY
				);
				SelectObject(bitmapDC, oldBitmap);
				DeleteDC(bitmapDC);
			}

			EndPaint(hWnd, &paint);
			return 0;
		}
		case WM_NCDESTROY:
			delete data;
			SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
			return 0;
		}

		return DefWindowProc(hWnd, message, wParam, lParam);
	}

	void CreateMainControls(HWND hWnd)
	{
		HWND title = CreateWindow(
			L"STATIC", L"Connect images using child windows and controls",
			WS_CHILD | WS_VISIBLE | SS_CENTER,
			20, 18, 1030, 28,
			hWnd, nullptr, g_instance, nullptr
		);
		SetControlFont(title);

		HWND canvasLabel = CreateWindow(
			L"STATIC", L"Connected child windows",
			WS_CHILD | WS_VISIBLE,
			20, 70, 250, 22,
			hWnd, nullptr, g_instance, nullptr
		);
		SetControlFont(canvasLabel);

		g_canvasWindow = CreateWindowEx(
			WS_EX_CLIENTEDGE,
			L"STATIC",
			L"",
			WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | SS_BLACKRECT,
			CANVAS_LEFT,
			CANVAS_TOP,
			CANVAS_WIDTH,
			CANVAS_HEIGHT,
			hWnd,
			nullptr,
			g_instance,
			nullptr
		);

		g_leftButton = CreateWindow(
			L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_BITMAP,
			25, 270, 40, 40, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_LEFT), g_instance, nullptr
		);
		g_rightButton = CreateWindow(
			L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_BITMAP,
			750, 270, 40, 40, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_RIGHT), g_instance, nullptr
		);
		SendMessage(g_leftButton, BM_SETIMAGE, IMAGE_BITMAP, reinterpret_cast<LPARAM>(g_leftArrow));
		SendMessage(g_rightButton, BM_SETIMAGE, IMAGE_BITMAP, reinterpret_cast<LPARAM>(g_rightArrow));

		HWND listLabel = CreateWindow(
			L"STATIC", L"Image list (maximum 10)",
			WS_CHILD | WS_VISIBLE,
			820, 70, 220, 22,
			hWnd, nullptr, g_instance, nullptr
		);
		SetControlFont(listLabel);

		g_listBox = CreateWindowEx(
			WS_EX_CLIENTEDGE, L"LISTBOX", L"",
			WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
			820, 95, 220, 170,
			hWnd, reinterpret_cast<HMENU>(IDC_LIST_IMAGES), g_instance, nullptr
		);
		SetControlFont(g_listBox);
		for (const ImageInfo& image : g_images)
		{
			SendMessage(g_listBox, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(image.name));
		}
		SendMessage(g_listBox, LB_SETCURSEL, 0, 0);

		HWND orderLabel = CreateWindow(
			L"STATIC", L"Selected image order",
			WS_CHILD | WS_VISIBLE,
			820, 278, 220, 22,
			hWnd, nullptr, g_instance, nullptr
		);
		SetControlFont(orderLabel);

		g_orderEdit = CreateWindowEx(
			WS_EX_CLIENTEDGE, L"EDIT", L"No images selected",
			WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY,
			820, 302, 220, 27,
			hWnd, reinterpret_cast<HMENU>(IDC_EDIT_ORDER), g_instance, nullptr
		);
		SetControlFont(g_orderEdit);

		g_selectButton = CreateWindow(
			L"BUTTON", L"Select", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			820, 350, 220, 32, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_SELECT), g_instance, nullptr
		);
		g_clearButton = CreateWindow(
			L"BUTTON", L"Clear", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			820, 390, 220, 32, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_CLEAR), g_instance, nullptr
		);
		g_moveButton = CreateWindow(
			L"BUTTON", L"Move left", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			820, 430, 220, 32, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_MOVE), g_instance, nullptr
		);
		g_stopButton = CreateWindow(
			L"BUTTON", L"Stop", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
			820, 470, 220, 32, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_STOP), g_instance, nullptr
		);
		g_completeButton = CreateWindow(
			L"BUTTON", L"Complete", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
			820, 510, 220, 32, hWnd,
			reinterpret_cast<HMENU>(IDC_BTN_COMPLETE), g_instance, nullptr
		);

		SetControlFont(g_selectButton);
		SetControlFont(g_clearButton);
		SetControlFont(g_moveButton);
		SetControlFont(g_stopButton);
		SetControlFont(g_completeButton);

		g_statusText = CreateWindow(
			L"STATIC", L"Select an image from the list.",
			WS_CHILD | WS_VISIBLE | SS_CENTER,
			20, 545, 770, 28,
			hWnd, reinterpret_cast<HMENU>(IDC_STATIC_STATUS), g_instance, nullptr
		);
		SetControlFont(g_statusText);

		EnableWindow(g_leftButton, FALSE);
		EnableWindow(g_rightButton, FALSE);
		EnableWindow(g_moveButton, FALSE);
		EnableWindow(g_stopButton, FALSE);
		EnableWindow(g_completeButton, FALSE);
	}

	LRESULT CALLBACK MainWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_CREATE:
			g_mainWindow = hWnd;
			for (ImageInfo& image : g_images)
			{
				image.bitmap = LoadBitmapFile(image.fileName);
			}
			g_leftArrow = CreateArrowBitmap(false);
			g_rightArrow = CreateArrowBitmap(true);
			CreateMainControls(hWnd);
			return 0;

		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
			case IDC_LIST_IMAGES:
				if (HIWORD(wParam) == LBN_DBLCLK)
				{
					AddSelectedImage();
				}
				return 0;
			case IDC_BTN_SELECT:
				AddSelectedImage();
				return 0;
			case IDC_BTN_CLEAR:
				ClearImages();
				return 0;
			case IDC_BTN_MOVE:
				if (!g_imageWindows.empty() && g_completed)
				{
					g_moving = true;
					SetTimer(hWnd, ID_TIMER_MOVE, 20, nullptr);
					EnableWindow(g_moveButton, FALSE);
					EnableWindow(g_stopButton, TRUE);
					SetStatus(L"The connected images are moving left.");
				}
				return 0;
			case IDC_BTN_STOP:
				StopMoving();
				SetStatus(L"Movement stopped.");
				return 0;
			case IDC_BTN_COMPLETE:
				StopMoving();
				SetCompletedState(true);
				SetStatus(L"Image connection is complete. Press Clear to start again.");
				return 0;
			case IDC_BTN_LEFT:
				ChangeCurrentImage(-1);
				return 0;
			case IDC_BTN_RIGHT:
				ChangeCurrentImage(1);
				return 0;
			}
			break;

		case WM_TIMER:
			if (wParam == ID_TIMER_MOVE && g_moving && !g_imageWindows.empty())
			{
				g_chainX -= MOVE_STEP;
				const int chainWidth = static_cast<int>(g_imageWindows.size()) * IMAGE_WIDTH;
				if (g_chainX + chainWidth < 0)
				{
					g_chainX = CANVAS_WIDTH;
				}
				UpdateImagePositions();
			}
			return 0;

		case WM_PAINT:
		{
			PAINTSTRUCT paint = {};
			HDC dc = BeginPaint(hWnd, &paint);
			RECT client = {};
			GetClientRect(hWnd, &client);
			FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(LTGRAY_BRUSH)));

			RECT header = { 0, 0, client.right, 55 };
			HBRUSH headerBrush = CreateSolidBrush(RGB(255, 193, 7));
			FillRect(dc, &header, headerBrush);
			DeleteObject(headerBrush);

			RECT canvas = { 18, 95, 792, 525 };
			HBRUSH canvasBrush = CreateSolidBrush(RGB(62, 62, 62));
			FillRect(dc, &canvas, canvasBrush);
			FrameRect(dc, &canvas, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
			EndPaint(hWnd, &paint);
			return 0;
		}

		case WM_DESTROY:
			StopMoving();
			for (ImageInfo& image : g_images)
			{
				if (image.bitmap != nullptr)
				{
					DeleteObject(image.bitmap);
					image.bitmap = nullptr;
				}
			}
			DeleteObject(g_leftArrow);
			DeleteObject(g_rightArrow);
			PostQuitMessage(0);
			return 0;
		}

		return DefWindowProc(hWnd, message, wParam, lParam);
	}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	g_instance = instance;

	Gdiplus::GdiplusStartupInput gdiplusInput;
	ULONG_PTR gdiplusToken = 0;
	if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr) != Gdiplus::Ok)
	{
		MessageBox(nullptr, L"Could not start GDI+.", L"Practice 7-1", MB_OK | MB_ICONERROR);
		return 0;
	}

	WNDCLASS imageClass = {};
	imageClass.lpfnWndProc = ImageWindowProc;
	imageClass.hInstance = instance;
	imageClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	imageClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
	imageClass.lpszClassName = IMAGE_CLASS;
	if (!RegisterClass(&imageClass))
	{
		Gdiplus::GdiplusShutdown(gdiplusToken);
		return 0;
	}

	WNDCLASS mainClass = {};
	mainClass.lpfnWndProc = MainWindowProc;
	mainClass.hInstance = instance;
	mainClass.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
	mainClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	mainClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(LTGRAY_BRUSH));
	mainClass.lpszClassName = MAIN_CLASS;
	if (!RegisterClass(&mainClass))
	{
		Gdiplus::GdiplusShutdown(gdiplusToken);
		return 0;
	}

	HWND hWnd = CreateWindow(
		MAIN_CLASS,
		L"Practice 7-1 - Connected Image Windows",
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		nullptr,
		nullptr,
		instance,
		nullptr
	);

	if (hWnd == nullptr)
	{
		Gdiplus::GdiplusShutdown(gdiplusToken);
		return 0;
	}

	ShowWindow(hWnd, showCommand);
	UpdateWindow(hWnd);

	MSG message = {};
	while (GetMessage(&message, nullptr, 0, 0))
	{
		TranslateMessage(&message);
		DispatchMessage(&message);
	}

	Gdiplus::GdiplusShutdown(gdiplusToken);
	return static_cast<int>(message.wParam);
}
