#include "InvitationScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"
#include "SoundManager.h"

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
	state = State::None;
	stageState = StageState::None;
	selectedIndex = -1;
	elapsedTime = 0.0f;
	t = 0.0f;
	alpha = 0;

	invitationBackground = resourceManager->GetImage(L"invitation.bg");
	
	lobbyButton = new UIButton;
	RECT lobbyRt = { 22, 195, 230, 269 };
	lobbyButton->SetRect(lobbyRt);
	lobbyButton->SetText(L"로비");
	lobbyButton->SetVisible(true);
	uiManager.AddUI(lobbyButton);

	libraryButton = new UIButton;
	RECT libraryRt = { 22, 512, 170, 577 };
	libraryButton->SetRect(libraryRt);
	libraryButton->SetText(L"서고");
	libraryButton->SetVisible(true);
	uiManager.AddUI(libraryButton);
	
	sentInvitation = new UIButton;
	RECT sentInviRt = { 1466, 909, 1835, 974 };
	sentInvitation->SetRect(sentInviRt);
	sentInvitation->SetVisible(true);
	uiManager.AddUI(sentInvitation);

	selectBook = new UIButton;
	RECT selectBookRt = { 432, 1589, 610, 1713 };
	selectBook->SetRect(selectBookRt);
	selectBook->SetVisible(true);
	uiManager.AddUI(selectBook);

	selectOverlaySrcRt = { 0, 0, 543, 1065 };
	selectOverlayRt = { 1396, 15, 1912, 1025 };

	selectEnemy[0] = new UIButton;
	selectRt[0] = { 819, 192, 906, 269 };
	selectEnemy[0]->SetRect(selectRt[0]);
	uiManager.AddUI(selectEnemy[0]);
	
	selectEnemy[1] = new UIButton;
	selectRt[1] = {829, 429, 897, 518};	
	selectEnemy[1]->SetRect(selectRt[1]);
	uiManager.AddUI(selectEnemy[1]);

	selectEnemy[2] = new UIButton;
	selectRt[2] = {829, 683, 898, 755};
	selectEnemy[2]->SetRect(selectRt[2]);
	uiManager.AddUI(selectEnemy[2]);

}

void InvitationScene::Finish()
{
	invitationBackground = nullptr;
	overlayBackground = nullptr;

	uiManager.Clear();
	lobbyButton = nullptr;
	libraryButton = nullptr;
	for (int i = 0; i < 3; ++i)
	{
		selectEnemy[i] = nullptr;
	}
	state = State::None;
	selectedIndex = -1;
	elapsedTime = 0.0f;
	t = 0.0f;
	alpha = 0;
}

void InvitationScene::Update(DeltaTime deltaTime)
{
	if (selectedIndex < 0 || state != State::FadeIn && state != State::Change)
		return;

	elapsedTime += deltaTime;

	t = elapsedTime / duration;

	if (t >= 1.0f)
	{
		t = 1.0f;
	}

	alpha = static_cast<BYTE>(255 * t);

	if (t >= 1.0f)
	{
		if (state == State::Change)
		{
			overlayBackground = changeOverlay;
			changeOverlay = nullptr;
		}
		state = State::Select;
		elapsedTime = 0.0f;
		alpha = 255;
	}
}

void InvitationScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, invitationBackground, backGroundRect);

	if (selectedIndex < 0)
		return;

	if (state == State::FadeIn)
	{
		overlayBackground->AlphaBlend(hDC, selectOverlayRt, selectOverlaySrcRt, alpha);
	}

	if (state == State::Change)
	{
		Renderer::DrawImageClip(hDC, overlayBackground, selectOverlaySrcRt, selectOverlayRt);
		changeOverlay->AlphaBlend(hDC, selectOverlayRt, selectOverlaySrcRt, alpha);
	}

	if (state == State::Select)
	{
		Renderer::DrawImageClip(hDC, overlayBackground, selectOverlaySrcRt, selectOverlayRt);
	}
}

void InvitationScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void InvitationScene::OnMouseDown(int x, int y)
{

	uiManager.OnLButtonDown(x, y);
}

void InvitationScene::OnMouseUp(int x, int y)
{
	uiManager.OnLButtonUp(x, y);

	if (lobbyButton != nullptr && lobbyButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Lobby);
		return;
	}
	if (sentInvitation != nullptr && sentInvitation->ConsumeClick())
	{
		if (selectedIndex < 0) return;
		if (sceneManager->GetSoundManager() != nullptr)
		{
			sceneManager->GetSoundManager()->Play(L"Asset\\Audio\\Ui_Invite.ogg");
		}

		switch (selectedIndex)
		{
		case 0:
			stageState = StageState::Xiao;
			break;
		case 1:
			stageState = StageState::Command;
			break;
		case 2:
			stageState = StageState::Mouse;
			break;
		}

		sceneManager->SetStageState(stageState);
		sceneManager->ChangeScene(SceneType::Placement);

		return;
	}
	if (libraryButton != nullptr && libraryButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Library);
		return;
	}
	for (int i = 0; i < 3; ++i) {
		if (selectEnemy[i] != nullptr && selectEnemy[i]->ConsumeClick())
		{
			if (selectedIndex != -1 && state == State::Select)
			{
				state = State::Change;
				changeOverlay = resourceManager->GetImage(L"selectOverlay" + std::to_wstring(i+1) + L".bg");
				selectedIndex = i;
				elapsedTime = 0.0f;
				t = 0.0f;
				alpha = 0;
				return;
			}
			else
			{
				overlayBackground = resourceManager->GetImage(L"selectOverlay" + std::to_wstring(i+1) + L".bg");
				selectedIndex = i;
				state = State::FadeIn;
				elapsedTime = 0.0f;
				t = 0.0f;
				alpha = 0;
				return;
			}
		}
	}

}
