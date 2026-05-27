#include "InvitationScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

InvitationScene::InvitationScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

InvitationScene::~InvitationScene()
{
}

void InvitationScene::Enter(const RECT& clientRect)
{
	backGroundRect = clientRect;

	invitationBackground = resourceManager->GetImage(L"invitation.bg");

	lobbyButton = new UIButton;
	RECT lobbyRect = { 17, 174, 75, 234 };
	lobbyButton->SetRect(lobbyRect);
	lobbyButton->SetText(L"로비");
	uiManager.AddUI(lobbyButton);

	libraryButton = new UIButton;
	RECT libraryRect = { 17, 294, 75, 354 };
	libraryButton->SetRect(libraryRect);
	libraryButton->SetText(L"도서관");
	uiManager.AddUI(libraryButton);

	invitationTargetButton = new UIButton;
	RECT invitationTargetRect = { 473, 377, 689, 542 };
	invitationTargetButton->SetRect(invitationTargetRect);
	invitationTargetButton->SetText(L"초대장");
	uiManager.AddUI(invitationTargetButton);

	receptionLevelButton = new UIButton;
	RECT receptionRect = { 666, 399, 769, 505 };
	receptionLevelButton->SetRect(receptionRect);
	receptionLevelButton->SetText(L"접대");
	uiManager.AddUI(receptionLevelButton);

	sendInvitationButton = new UIButton;
	RECT sendRect = { 1540, 850, 1780, 930 };
	sendInvitationButton->SetRect(sendRect);
	sendInvitationButton->SetText(L"접대 시작");
	uiManager.AddUI(sendInvitationButton);
}

void InvitationScene::Finish()
{
	uiManager.Clear();

	lobbyButton = nullptr;
	libraryButton = nullptr;
	invitationTargetButton = nullptr;
	receptionLevelButton = nullptr;
	sendInvitationButton = nullptr;
	invitationBackground = nullptr;
}

void InvitationScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void InvitationScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, invitationBackground, backGroundRect);
	uiManager.Render(hDC);
	RenderOverlay(hDC);

	std::wstring targetText = L"선택 손님: " + std::to_wstring(selectedTargetIndex + 1);
	std::wstring levelText = L"접대 등급: " + std::to_wstring(selectedReceptionLevel);
	TextOut(hDC, 1120, 390, targetText.c_str(), (int)targetText.length());
	TextOut(hDC, 1120, 430, levelText.c_str(), (int)levelText.length());
}

void InvitationScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void InvitationScene::OnMouseDown(int x, int y)
{
	if (currentOverlay != InvitationOverlay::None)
	{
		return;
	}

	uiManager.OnLButtonDown(x, y);
}

void InvitationScene::ShowTargetSelectOverlay()
{
	currentOverlay = InvitationOverlay::TargetSelect;
}

void InvitationScene::ShowReceptionLevelSelectOverlay()
{
	currentOverlay = InvitationOverlay::ReceptionLevelSelect;
}

void InvitationScene::RenderOverlay(HDC hDC)
{
	if (currentOverlay == InvitationOverlay::None)
	{
		return;
	}

	RECT panelRect = { 620, 260, 1300, 760 };
	HBRUSH panelBrush = CreateSolidBrush(RGB(245, 245, 245));
	HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, panelBrush);
	Rectangle(hDC, panelRect.left, panelRect.top, panelRect.right, panelRect.bottom);
	SelectObject(hDC, oldBrush);
	DeleteObject(panelBrush);

	const wchar_t* title = currentOverlay == InvitationOverlay::TargetSelect
		? L"초대할 손님 선택"
		: L"접대 등급 선택";
	TextOut(hDC, panelRect.left + 40, panelRect.top + 35, title, lstrlen(title));

	for (int i = 0; i < 3; i++)
	{
		RECT optionRect = { panelRect.left + 70, panelRect.top + 110 + i * 105, panelRect.right - 70, panelRect.top + 180 + i * 105 };
		bool selected = currentOverlay == InvitationOverlay::TargetSelect
			? selectedTargetIndex == i
			: selectedReceptionLevel == i + 1;

		HBRUSH optionBrush = CreateSolidBrush(selected ? RGB(210, 225, 245) : RGB(225, 225, 225));
		oldBrush = (HBRUSH)SelectObject(hDC, optionBrush);
		Rectangle(hDC, optionRect.left, optionRect.top, optionRect.right, optionRect.bottom);
		SelectObject(hDC, oldBrush);
		DeleteObject(optionBrush);

		std::wstring label = currentOverlay == InvitationOverlay::TargetSelect
			? L"손님 " + std::to_wstring(i + 1)
			: L"등급 " + std::to_wstring(i + 1);
		DrawText(hDC, label.c_str(), -1, &optionRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}

	RECT closeRect = { panelRect.right - 140, panelRect.bottom - 70, panelRect.right - 40, panelRect.bottom - 30 };
	DrawText(hDC, L"ESC", -1, &closeRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void InvitationScene::HandleOverlayClick(int x, int y)
{
	RECT panelRect = { 620, 260, 1300, 760 };

	for (int i = 0; i < 3; i++)
	{
		RECT optionRect = { panelRect.left + 70, panelRect.top + 110 + i * 105, panelRect.right - 70, panelRect.top + 180 + i * 105 };
		if (x >= optionRect.left && x <= optionRect.right && y >= optionRect.top && y <= optionRect.bottom)
		{
			if (currentOverlay == InvitationOverlay::TargetSelect)
			{
				selectedTargetIndex = i;
			}
			else if (currentOverlay == InvitationOverlay::ReceptionLevelSelect)
			{
				selectedReceptionLevel = i + 1;
			}
			currentOverlay = InvitationOverlay::None;
			return;
		}
	}

	if (x < panelRect.left || x > panelRect.right || y < panelRect.top || y > panelRect.bottom)
	{
		currentOverlay = InvitationOverlay::None;
	}
}

void InvitationScene::OnKeyDown(WPARAM key)
{
	if (key == VK_ESCAPE)
	{
		if (currentOverlay != InvitationOverlay::None)
		{
			currentOverlay = InvitationOverlay::None;
		}
		else
		{
			sceneManager->ChangeScene(SceneType::Lobby);
		}
	}
}

void InvitationScene::OnMouseUp(int x, int y)
{
	if (currentOverlay != InvitationOverlay::None)
	{
		HandleOverlayClick(x, y);
		return;
	}

	uiManager.OnLButtonUp(x, y);

	if (lobbyButton != nullptr && lobbyButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Lobby);
		return;
	}

	if (libraryButton != nullptr && libraryButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Library);
		return;
	}

	if (invitationTargetButton != nullptr && invitationTargetButton->ConsumeClick())
	{
		ShowTargetSelectOverlay();
		return;
	}

	if (receptionLevelButton != nullptr && receptionLevelButton->ConsumeClick())
	{
		ShowReceptionLevelSelectOverlay();
		return;
	}

	if (sendInvitationButton != nullptr && sendInvitationButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Placement);
		return;
	}
}