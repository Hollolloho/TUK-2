#pragma once

#include "Common.h"

class Renderer
{
public:
	//원하는 크기로 확대 축소
	static void DrawImage(HDC hDC, CImage* image, const RECT& dest);

	// 원본 이미지를 일부 영역만 출력하는 함수
	static void DrawImageClip(HDC hDC, CImage* image, const RECT& src, const RECT& dest);

	static void FillRectAlpha(HDC hDC, const RECT& dest, COLORREF color, BYTE alpha);
};
