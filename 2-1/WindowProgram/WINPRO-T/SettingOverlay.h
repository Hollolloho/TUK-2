#pragma once

#include "Common.h"

class ResourceManager;
class SceneManager;
class SoundManager;

class SettingOverlay
{
	enum class Page
	{
		Main,
		Sound
	};

	bool visible = false;
	Page currentPage = Page::Main;
	bool masterDragging = false;
	bool bgmDragging = false;
	bool sfxDragging = false;

	RECT overlayRt{};
	RECT resumeButtonRt{};
	RECT soundButtonRt{};
	RECT titleButtonRt{};
	RECT quitButtonRt{};
	RECT backButtonRt{};
	RECT masterSliderRt{};
	RECT bgmSliderRt{};
	RECT sfxSliderRt{};

	CImage* settingSceneImage = nullptr;
	CImage* soundSettingImage = nullptr;
	SceneManager* sceneManager = nullptr;
	SoundManager* soundManager = nullptr;
	HWND hWnd = nullptr;

	float masterVolume = 1.0f;
	float bgmVolume = 1.0f;
	float sfxVolume = 1.0f;

	RECT ScaleRect(int left, int top, int right, int bottom) const;
	float VolumeFromMouseX(int mouseX, const RECT& sliderRt) const;
	void UpdateMasterVolume(int mouseX);
	void UpdateBgmVolume(int mouseX);
	void UpdateSfxVolume(int mouseX);
	void RenderPanelImage(HDC hDC, CImage* image) const;
	void RenderSlider(HDC hDC, const RECT& sliderRt, float volume) const;

public:
	void Init(
		ResourceManager* resourceManager,
		SoundManager* soundManager,
		SceneManager* sceneManager,
		HWND hWnd,
		const RECT& clientRt
	);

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
