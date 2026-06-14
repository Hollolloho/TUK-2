#include "Renderer.h"

// 이 프로젝트를 빌드할 때 Msimg32.lib 라이브러리도 같이 연결해라
#include <algorithm>
#include <map>
#include <tuple>

#pragma comment(lib, "Msimg32.lib")

namespace
{
	struct MirroredSpriteKey
	{
		const CImage* image = nullptr;
		RECT source{};
		int width = 0;
		int height = 0;

		bool operator<(const MirroredSpriteKey& other) const
		{
			return std::tie(
				image, source.left, source.top, source.right, source.bottom, width, height) <
				std::tie(
					other.image, other.source.left, other.source.top,
					other.source.right, other.source.bottom, other.width, other.height);
		}
	};

	std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> generatedBitmaps;
	std::map<MirroredSpriteKey, std::unique_ptr<Gdiplus::Bitmap>> mirroredSprites;

	Gdiplus::PrivateFontCollection& GetCardFontCollection()
	{
		static Gdiplus::PrivateFontCollection collection;
		static bool initialized = false;
		if (!initialized)
		{
			collection.AddFontFile(L"Asset\\font\\Arita_Buri_KR\\Arita Buri KR\\AritaBuriKR-Medium.ttf");
			collection.AddFontFile(L"Asset\\font\\Arita_Buri_KR\\Arita Buri KR\\AritaBuriKR-SemiBold.ttf");
			collection.AddFontFile(L"Asset\\font\\Arita_Buri_KR\\Arita Buri KR\\AritaBuriKR-Bold.ttf");
			initialized = true;
		}
		return collection;
	}
}
void Renderer::DrawImage(HDC hDC, CImage* image, const RECT& dest)
{
	if (image == nullptr)
		return;

	if (image->IsNull())
		return;
	if (image->GetWidth() <= 0 || image->GetHeight() <= 0)
		return;

	int width = dest.right - dest.left;
	int height = dest.bottom - dest.top;
	if (width <= 0 || height <= 0)
		return;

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
	if (image->GetWidth() <= 0 || image->GetHeight() <= 0)
		return;

	int destW = dest.right - dest.left;
	int destH = dest.bottom - dest.top;

	int srcW = src.right - src.left;
	int srcH = src.bottom - src.top;
	if (destW <= 0 || destH <= 0 || srcW <= 0 || srcH <= 0)
		return;

	if (src.left < 0 || src.top < 0 ||
		src.right > image->GetWidth() || src.bottom > image->GetHeight())
		return;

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

	HDC hMemDC = CreateCompatibleDC(hDC);
	if (hMemDC == nullptr)
	{
		return;
	}

	HBITMAP hBitmap = CreateCompatibleBitmap(hDC, 1, 1);
	if (hBitmap == nullptr)
	{
		DeleteDC(hMemDC);
		return;
	}

	HBITMAP hOldBitmap = static_cast<HBITMAP>(SelectObject(hMemDC, hBitmap));

	HBRUSH hBrush = CreateSolidBrush(color);
	if (hBrush != nullptr)
	{
		RECT r = { 0, 0, 1, 1 };
		FillRect(hMemDC, &r, hBrush);
		DeleteObject(hBrush);
	}

	BLENDFUNCTION blend{};
	blend.BlendOp = AC_SRC_OVER;
	blend.BlendFlags = 0;
	blend.SourceConstantAlpha = alpha;
	blend.AlphaFormat = 0;

	AlphaBlend(
		hDC,
		dest.left,
		dest.top,
		width,
		height,
		hMemDC,
		0, 0,
		1, 1,
		blend
	);

	SelectObject(hMemDC, hOldBitmap);
	DeleteObject(hBitmap);
	DeleteDC(hMemDC);
}

Gdiplus::Bitmap* Renderer::GetMirroredSprite(
	CImage* image,
	const RECT& sourceRect,
	int destinationWidth,
	int destinationHeight)
{
	if (image == nullptr || image->IsNull() ||
		image->GetBPP() != 32 || image->GetBits() == nullptr ||
		destinationWidth <= 0 || destinationHeight <= 0)
	{
		return nullptr;
	}

	const int sourceWidth = sourceRect.right - sourceRect.left;
	const int sourceHeight = sourceRect.bottom - sourceRect.top;
	if (sourceWidth <= 0 || sourceHeight <= 0)
	{
		return nullptr;
	}

	MirroredSpriteKey key{ image, sourceRect, destinationWidth, destinationHeight };
	auto cached = mirroredSprites.find(key);
	if (cached != mirroredSprites.end())
	{
		return cached->second.get();
	}

	auto mirrored = std::make_unique<Gdiplus::Bitmap>(
		destinationWidth,
		destinationHeight,
		PixelFormat32bppPARGB);
	Gdiplus::Rect lockRect(0, 0, destinationWidth, destinationHeight);
	Gdiplus::BitmapData bitmapData{};
	if (mirrored->LockBits(
		&lockRect,
		Gdiplus::ImageLockModeWrite,
		PixelFormat32bppPARGB,
		&bitmapData) != Gdiplus::Ok)
	{
		return nullptr;
	}

	BYTE* sourceBits = static_cast<BYTE*>(image->GetBits());
	const int sourcePitch = image->GetPitch();
	BYTE* outputBits = static_cast<BYTE*>(bitmapData.Scan0);

	for (int y = 0; y < destinationHeight; ++y)
	{
		int sourceY = sourceRect.top + y * sourceHeight / destinationHeight;
		BYTE* sourceRow = sourceBits + sourceY * sourcePitch;
		BYTE* outputRow = outputBits + y * bitmapData.Stride;
		for (int x = 0; x < destinationWidth; ++x)
		{
			int sourceX = sourceRect.right - 1 - x * sourceWidth / destinationWidth;
			BYTE* sourcePixel = sourceRow + sourceX * 4;
			BYTE* outputPixel = outputRow + x * 4;
			const BYTE alpha = sourcePixel[3];
			outputPixel[0] = (BYTE)(sourcePixel[0] * alpha / 255);
			outputPixel[1] = (BYTE)(sourcePixel[1] * alpha / 255);
			outputPixel[2] = (BYTE)(sourcePixel[2] * alpha / 255);
			outputPixel[3] = alpha;
		}
	}
	mirrored->UnlockBits(&bitmapData);

	Gdiplus::Bitmap* result = mirrored.get();
	mirroredSprites.emplace(key, std::move(mirrored));
	return result;
}

std::unique_ptr<Gdiplus::FontFamily> Renderer::CreateCardFontFamily()
{
	auto family = std::make_unique<Gdiplus::FontFamily>(L"Arita Buri KR", &GetCardFontCollection());
	if (family->GetLastStatus() == Gdiplus::Ok)
	{
		return family;
	}
	return std::make_unique<Gdiplus::FontFamily>(L"Malgun Gothic");
}

Gdiplus::Bitmap* Renderer::FindCachedBitmap(const std::wstring& key)
{
	auto found = generatedBitmaps.find(key);
	return found != generatedBitmaps.end() ? found->second.get() : nullptr;
}

Gdiplus::Bitmap* Renderer::StoreCachedBitmap(
	const std::wstring& key,
	std::unique_ptr<Gdiplus::Bitmap> bitmap)
{
	if (bitmap == nullptr)
	{
		return nullptr;
	}
	Gdiplus::Bitmap* result = bitmap.get();
	generatedBitmaps[key] = std::move(bitmap);
	return result;
}

void Renderer::ClearCachedResources()
{
	mirroredSprites.clear();
	generatedBitmaps.clear();
}
