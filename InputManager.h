#pragma once

#include "Common.h"

class InputManager
{
private:
	bool currentKeyState[256]{};
	bool prevKeyState[256]{};

public:
	void Update();

	bool IsKeyDown(int key) const;
	bool IsKeyPressed(int key) const;
	bool IsKeyUp(int key) const;
};
