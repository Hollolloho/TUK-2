#pragma once

#include <windows.h>
#include "SceneManager.h"
#include "ResourceManager.h"
#include "GameDataManager.h"
#include "PlayerData.h"
#include "InputManager.h"
#include "SettingOverlay.h"
#include "SoundManager.h"

class Game
{
private: 
	SceneManager sceneManager;
	ResourceManager resourceManager;
	GameDataManager gameDataManager;
	InputManager inputManager;
	SoundManager soundManager;
	SettingOverlay settingOverlay;
	PlayerData playerData;

	HWND hWnd = nullptr;
	RECT clientRect;

	void InitPlayerData();
public:
	void Init(HWND hWnd);
	void Finish();

	void Update(DeltaTime deltaTime);
	void Render(HDC hDC);

	void OnMouseDown(int x, int y);
	void OnMouseUp(int x, int y);
	void OnRightMouseDown(int x, int y);
	void OnMouseMove(int x, int y);
	void OnKeyDown(WPARAM key);

	CImage* GetImage(const std::wstring& key);
};

