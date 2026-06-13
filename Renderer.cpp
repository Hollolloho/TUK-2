#include "Renderer.h"

// 이 프로젝트를 빌드할 때 Msimg32.lib 라이브러리도 같이 연결해라
#pragma comment(lib, "Msimg32.lib")

void Renderer::DrawImage(HDC hDC, CImage* image, const RECT& dest)
{
	if (image == nullptr)
		return;

	if (image->IsNull())
		return;

	int width = dest.right - dest.left;
	int height = dest.bottom - dest.top;

	int oldStretchMode = SetStretchBltMode(hDC, HALFTONE);
	SetBrushOrgEx(hDC, 0, 0, nullptr);
	image->Draw(hDC, dest.left, dest.top, width, height);
	SetStretchBltMode(hDC, oldStretchMode);
}

void Renderer::DrawImageClip(HDC hDC, CImage* image, const RECT& src, const RECT& dest)
{
	if (image == nullptr)
		return;

	if (image->IsNull())
		return;

	int destW = dest.right - dest.left;
	int destH = dest.bottom - dest.top;

	int srcW = src.right - src.left;
	int srcH = src.bottom - src.top;

	int oldStretchMode = SetStretchBltMode(hDC, HALFTONE);

	SetBrushOrgEx(hDC, 0, 0, nullptr);
	image->Draw(hDC, dest.left, dest.top, destW, destH,
		src.left, src.top, srcW, srcH);
	SetStretchBltMode(hDC, oldStretchMode);
}

void Renderer::FillRectAlpha(
	HDC hDC,
	const RECT& dest,
	COLORREF color,
	BYTE alpha
)
{
	const int width = dest.right - dest.left;
	const int height = dest.bottom - dest.top;
	if (width <= 0 || height <= 0 || alpha == 0)
	{
		return;
	}

	HDC layerDC = CreateCompatibleDC(hDC);
	HBITMAP layerBitmap = CreateCompatibleBitmap(hDC, width, height);
	HBITMAP oldBitmap = static_cast<HBITMAP>(
		SelectObject(layerDC, layerBitmap)
	);
	HBRUSH brush = CreateSolidBrush(color);
	RECT layerRt{ 0, 0, width, height };
	FillRect(layerDC, &layerRt, brush);

	BLENDFUNCTION blend{};
	blend.BlendOp = AC_SRC_OVER;
	blend.SourceConstantAlpha = alpha;
	AlphaBlend(
		hDC,
		dest.left,
		dest.top,
		width,
		height,
		layerDC,
		0,
		0,
		width,
		height,
		blend
	);

	DeleteObject(brush);
	SelectObject(layerDC, oldBitmap);
	DeleteObject(layerBitmap);
	DeleteDC(layerDC);
}

