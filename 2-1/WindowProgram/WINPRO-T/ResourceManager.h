#pragma once

#include "Common.h"
#include <gdiplus.h>
#include <map>
#include <memory>

enum class DiceFaceType;

class ResourceManager {
private:
	// wstring : 이름, CImage : 이미지의 주소
	// map : 이름을 이용해서 그 이미지의 주소를 알 수 있음.

	std::map<std::wstring, std::unique_ptr<CImage>> imageMap;
	std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> bitmapMap;
	std::map<std::wstring, RECT> opaqueBoundsMap;
	std::map<const CImage*, RECT> opaqueBoundsByImage;

public:
	ResourceManager();
	~ResourceManager();

	bool LoadPng(const std::wstring& key, const std::wstring& path);

	CImage* GetImage(const std::wstring& key);
	Gdiplus::Bitmap* GetBitmap(const std::wstring& path);
	CImage* GetBattlePageImage(const std::wstring& pageName);
	RECT GetOpaqueBounds(const std::wstring& key);
	RECT GetOpaqueBounds(const CImage* image) const;
	static std::wstring NormalizeBattlePageName(const std::wstring& pageName);
	static const wchar_t* GetBattleCardArtPath(const std::wstring& pageName);
	static const wchar_t* GetBattleCardArtKey(const std::wstring& pageName);
	static bool HasRuntimeBattleCardArt(const std::wstring& pageName);
	static const wchar_t* GetDiceFaceIconPath(DiceFaceType faceType, bool isCounter = false);

	void LoadAll();
	void Clear();
};
