#pragma once

#include "Common.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "SceneManager.h"

SoundManager soundManageer;
SceneManager* sceneManager;

class SettingOverlay
{
	bool visible = false;
	
	RECT overlayRt{};
	RECT closeButtonRt{};
	RECT resumeButtonRt{};
	RECT bgmSliderRt{};
	RECT sfxSliderRt{};

	CImage* settingImage = nullptr;

	float bgmVolume = 1.0f;
	float sfxVolume = 1.0f;

public:
	void Init(ResourceManager* resourceManager, const RECT& clientRt);
	
	void Open();
	void Close();
	bool isVisible() const;

	void Update(DeltaTime deltaTime);
	void Render(HDC hDC);
	
	void OnMouseDown(int x, int y);
	void OnMouseUp(int x, int y);
	void OnMouseMove(int x, int y);
	void OnKeyDown(WPARAM key);
};