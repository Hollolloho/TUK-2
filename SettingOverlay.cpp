#include "SettingOverlay.h"
#include "ResourceManager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "SoundManager.h"
#include <algorithm>

RECT SettingOverlay::ScaleRect(
	int left,
	int top,
	int right,
	int bottom
) const
{
	const int width = overlayRt.right - overlayRt.left;
	const int height = overlayRt.bottom - overlayRt.top;

	return
	{
		overlayRt.left + left * width / 1920,
		overlayRt.top + top * height / 1080,
		overlayRt.left + right * width / 1920,
		overlayRt.top + bottom * height / 1080
	};
}

float SettingOverlay::VolumeFromMouseX(
	int mouseX,
	const RECT& sliderRt
) const
{
	const int width = sliderRt.right - sliderRt.left;
	if (width <= 0)
	{
		return 0.0f;
	}

	const float volume =
		static_cast<float>(mouseX - sliderRt.left) /
		static_cast<float>(width);

	return std::clamp(volume, 0.0f, 1.0f);
}

void SettingOverlay::Init(
	ResourceManager* resourceManager,
	SoundManager* soundManager,
	SceneManager* sceneManager,
	HWND hWnd,
	const RECT& clientRt
)
{
	settingSceneImage = resourceManager->GetImage(L"setting.scene");
	soundSettingImage = resourceManager->GetImage(L"setting.sound");
	this->soundManager = soundManager;
	this->sceneManager = sceneManager;
	this->hWnd = hWnd;

	overlayRt = clientRt;
	resumeButtonRt = ScaleRect(720, 285, 1200, 410);
	soundButtonRt = ScaleRect(720, 410, 1200, 530);
	titleButtonRt = ScaleRect(650, 530, 1270, 655);
	quitButtonRt = ScaleRect(720, 650, 1200, 775);

	masterSliderRt = ScaleRect(780, 315, 1450, 395);
	bgmSliderRt = ScaleRect(780, 455, 1450, 535);
	sfxSliderRt = ScaleRect(780, 590, 1450, 670);
	backButtonRt = ScaleRect(750, 775, 1170, 880);

	if (soundManager != nullptr)
	{
		masterVolume = soundManager->GetMasterVolume();
		bgmVolume = soundManager->GetBgmVolume();
		sfxVolume = soundManager->GetSfxVolume();
	}

	visible = false;
	currentPage = Page::Main;
}

void SettingOverlay::Open()
{
	visible = true;
	currentPage = Page::Main;
}

void SettingOverlay::Close()
{
	visible = false;
	currentPage = Page::Main;
	masterDragging = false;
	bgmDragging = false;
	sfxDragging = false;
}

bool SettingOverlay::isVisible() const
{
	return visible;
}

void SettingOverlay::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void SettingOverlay::Render(HDC hDC)
{
	if (!visible)
	{
		return;
	}

	Renderer::FillRectAlpha(hDC, overlayRt, RGB(0, 0, 0), 145);

	if (currentPage == Page::Main)
	{
		RenderPanelImage(hDC, settingSceneImage);
		return;
	}

	RenderPanelImage(hDC, soundSettingImage);
	RenderSlider(hDC, masterSliderRt, masterVolume);
	RenderSlider(hDC, bgmSliderRt, bgmVolume);
	RenderSlider(hDC, sfxSliderRt, sfxVolume);
}

void SettingOverlay::OnMouseDown(int x, int y)
{
	if (!visible)
	{
		return;
	}

	const POINT point{ x, y };

	if (currentPage == Page::Main)
	{
		if (PtInRect(&resumeButtonRt, point))
		{
			Close();
		}
		else if (PtInRect(&soundButtonRt, point))
		{
			currentPage = Page::Sound;
		}
		else if (PtInRect(&titleButtonRt, point))
		{
			Close();
			if (sceneManager != nullptr)
			{
				sceneManager->ChangeScene(SceneType::Title);
			}
		}
		else if (PtInRect(&quitButtonRt, point) && hWnd != nullptr)
		{
			PostMessage(hWnd, WM_CLOSE, 0, 0);
		}
		return;
	}

	if (PtInRect(&backButtonRt, point))
	{
		currentPage = Page::Main;
	}
	else if (PtInRect(&masterSliderRt, point))
	{
		masterDragging = true;
		UpdateMasterVolume(x);
	}
	else if (PtInRect(&bgmSliderRt, point))
	{
		bgmDragging = true;
		UpdateBgmVolume(x);
	}
	else if (PtInRect(&sfxSliderRt, point))
	{
		sfxDragging = true;
		UpdateSfxVolume(x);
	}
}

void SettingOverlay::OnMouseUp(int x, int y)
{
	(void)y;

	if (masterDragging)
	{
		UpdateMasterVolume(x);
	}

	if (bgmDragging)
	{
		UpdateBgmVolume(x);
	}

	if (sfxDragging)
	{
		UpdateSfxVolume(x);
	}

	masterDragging = false;
	bgmDragging = false;
	sfxDragging = false;
}

void SettingOverlay::OnMouseMove(int x, int y)
{
	(void)y;

	if (masterDragging)
	{
		UpdateMasterVolume(x);
	}

	if (bgmDragging)
	{
		UpdateBgmVolume(x);
	}

	if (sfxDragging)
	{
		UpdateSfxVolume(x);
	}
}

void SettingOverlay::OnKeyDown(WPARAM key)
{
	if (key != VK_ESCAPE)
	{
		return;
	}

	if (currentPage == Page::Sound)
	{
		currentPage = Page::Main;
		masterDragging = false;
		bgmDragging = false;
		sfxDragging = false;
	}
	else
	{
		Close();
	}
}

void SettingOverlay::UpdateMasterVolume(int mouseX)
{
	masterVolume = VolumeFromMouseX(mouseX, masterSliderRt);

	if (soundManager != nullptr)
	{
		soundManager->SetMasterVolume(masterVolume);
	}
}

void SettingOverlay::UpdateBgmVolume(int mouseX)
{
	bgmVolume = VolumeFromMouseX(mouseX, bgmSliderRt);

	if (soundManager != nullptr)
	{
		soundManager->SetBgmVolume(bgmVolume);
	}
}

void SettingOverlay::UpdateSfxVolume(int mouseX)
{
	sfxVolume = VolumeFromMouseX(mouseX, sfxSliderRt);

	if (soundManager != nullptr)
	{
		soundManager->SetSfxVolume(sfxVolume);
	}
}

void SettingOverlay::RenderPanelImage(HDC hDC, CImage* image) const
{
	if (image == nullptr || image->IsNull())
	{
		return;
	}

	const int width = image->GetWidth();
	const int height = image->GetHeight();
	const int horizontalCrop = width * 3 / 100;
	const RECT sourceRt
	{
		horizontalCrop,
		0,
		width - horizontalCrop,
		height
	};

	Renderer::DrawImageClip(hDC, image, sourceRt, overlayRt);
}

void SettingOverlay::RenderSlider(
	HDC hDC,
	const RECT& sliderRt,
	float volume
) const
{
	const int centerY = (sliderRt.top + sliderRt.bottom) / 2;
	const int knobX = sliderRt.left +
		static_cast<int>((sliderRt.right - sliderRt.left) * volume);

	HPEN emptyPen = CreatePen(PS_SOLID, 6, RGB(67, 55, 39));
	HPEN filledPen = CreatePen(PS_SOLID, 6, RGB(211, 157, 82));
	HBRUSH knobBrush = CreateSolidBrush(RGB(232, 190, 118));

	HPEN oldPen = static_cast<HPEN>(SelectObject(hDC, emptyPen));
	MoveToEx(hDC, sliderRt.left, centerY, nullptr);
	LineTo(hDC, sliderRt.right, centerY);

	SelectObject(hDC, filledPen);
	MoveToEx(hDC, sliderRt.left, centerY, nullptr);
	LineTo(hDC, knobX, centerY);

	HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hDC, knobBrush));
	Ellipse(hDC, knobX - 11, centerY - 11, knobX + 11, centerY + 11);

	SelectObject(hDC, oldBrush);
	SelectObject(hDC, oldPen);
	DeleteObject(knobBrush);
	DeleteObject(filledPen);
	DeleteObject(emptyPen);
}
