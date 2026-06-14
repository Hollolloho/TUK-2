#include "Application.h"

void Application::Init(HWND hWnd)
{
	this->hWnd = hWnd;

	game.Init(hWnd);
}

void Application::Finish()
{
	game.Finish();
}

void Application::Update(DeltaTime deltaTime)
{
	game.Update(deltaTime);
}

void Application::Render(HDC hDC)
{
	game.Render(hDC);
}

void Application::OnMouseDown(int x, int y)
{
	game.OnMouseDown(x, y);
}

void Application::OnMouseUp(int x, int y)
{
	game.OnMouseUp(x, y);
}

void Application::OnRightMouseDown(int x, int y)
{
	game.OnRightMouseDown(x, y);
}

void Application::OnMouseMove(int x, int y)
{
	game.OnMouseMove(x, y);
}

void Application::OnKeyDown(WPARAM key)
{
	game.OnKeyDown(key);
}

CImage* Application::GetImage(const std::wstring& key)
{
	return game.GetImage(key);
}
