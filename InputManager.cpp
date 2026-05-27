#include "InputManager.h"

void InputManager::Update()
{
	for (int i = 0; i < 256; i++)
	{
		prevKeyState[i] = currentKeyState[i];
		currentKeyState[i] = (GetAsyncKeyState(i) & 0x8000) != 0;
	}
}

bool InputManager::IsKeyDown(int key) const
{
	if (key < 0 || key >= 256)
	{
		return false;
	}

	return currentKeyState[key];
}

bool InputManager::IsKeyPressed(int key) const
{
	if (key < 0 || key >= 256)
	{
		return false;
	}

	return currentKeyState[key] && !prevKeyState[key];
}

bool InputManager::IsKeyUp(int key) const
{
	if (key < 0 || key >= 256)
	{
		return false;
	}

	return !currentKeyState[key] && prevKeyState[key];
}
