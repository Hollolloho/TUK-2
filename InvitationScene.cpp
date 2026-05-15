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
	lobbyButton->SetText(L"?꾩꽌愿");
	uiManager.AddUI(lobbyButton);

	libraryButton = new UIButton;
	RECT libraryRect = { 17, 294, 75, 354 };
	libraryButton->SetRect(libraryRect);
	libraryButton->SetText(L"?쒓퀬");
	uiManager.AddUI(libraryButton);

	invitationTargetButton = new UIButton;
	RECT invitationTargetRect = { 473, 377, 689, 542 };
	invitationTargetButton->SetRect(invitationTargetRect);
	invitationTargetButton->SetText(L"?좏깮");
	uiManager.AddUI(invitationTargetButton);

	receptionLevelButton = new UIButton;
	RECT receptionRect = { 666, 399, 769, 505 };
	receptionLevelButton->SetRect(receptionRect);
	receptionLevelButton->SetText(L"?ㅽ뀒?댁? ?좏깮");
	uiManager.AddUI(receptionLevelButton);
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
}

void InvitationScene::ShowTargetSelectOverlay()
{
	currentOverlay = InvitationOverlay::TargetSelect;
}

void InvitationScene::ShowReceptionLevelSelectOverlay()
{
	currentOverlay = InvitationOverlay::ReceptionLevelSelect;
}
