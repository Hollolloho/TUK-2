#pragma once

#include "Common.h"
#include <gdiplus.h>
#include <memory>
#include <string>

class Renderer
{
public:
	//원하는 크기로 확대 축소
	static void DrawImage(HDC hDC, CImage* image, const RECT& dest);

	// 원본 이미지를 일부 영역만 출력하는 함수
	static void DrawImageClip(HDC hDC, CImage* image, const RECT& src, const RECT& dest);

	static void FillRectAlpha(HDC hDC, const RECT& dest, COLORREF color, BYTE alpha);
	static Gdiplus::Bitmap* GetMirroredSprite(
		CImage* image,
		const RECT& sourceRect,
		int destinationWidth,
		int destinationHeight);
	static std::unique_ptr<Gdiplus::FontFamily> CreateCardFontFamily();
	static Gdiplus::Bitmap* FindCachedBitmap(const std::wstring& key);
	static Gdiplus::Bitmap* StoreCachedBitmap(
		const std::wstring& key,
		std::unique_ptr<Gdiplus::Bitmap> bitmap);
	static void ClearCachedResources();
};
