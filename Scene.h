#pragma once

#include "Common.h"
#include <windows.h>
#include <atlimage.h>

class Scene
{
public:
	virtual ~Scene();

	virtual void Enter(const RECT& rt);
	virtual void Finish();

	// = 0 은 순수 가상 함수
	virtual void Update(DeltaTime deltaTime) = 0;
	virtual void Render(HDC hDC) = 0;

	virtual void OnMouseDown(int x, int y);
	virtual void OnMouseUp(int x, int y);
	virtual void OnRightMouseDown(int x, int y);
	virtual void OnMouseMove(int x, int y);
	virtual void OnKeyDown(WPARAM key);
};
