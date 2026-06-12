#include "SettingOverlay.h"

void SettingOverlay::Init(ResourceManager* resourceManager, const RECT& clientRt)
{
	settingImage = resourceManager->GetImage(L"Setting.bg");

	overlayRt = clientRt;

	visible = false;
}

void SettingOverlay::Open()
{
	visible = true;
}

void SettingOverlay::Close()
{
	visible = false;
}

void SettingOverlay::OnMouseDown(int x, int y)
{
	sceneManager->OnMouseDown(x, y);
}

void SettingOverlay::OnMouseUp(int x, int  y)
{
	sceneManager->OnMouseUp(x, y);
}

void SettingOverlay::OnMouseMove(int x, int y)
{
	sceneManager->OnMouseMove(x, y);
}

void SettingOverlay::OnKeyDown(WPARAM key)
{
	sceneManager->OnKeyDown(key);
}