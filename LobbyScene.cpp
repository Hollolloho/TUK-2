#include "LobbyScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

LobbyScene::LobbyScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

LobbyScene::~LobbyScene()
{

}
void LobbyScene::Enter(const RECT& clientRect)
{
	backgroundRect = clientRect;

	lobbyBackGround = resourceManager->GetImage(L"lobby.bg");

	invitationButton = new UIButton;
	RECT invitationRect = { 40, 150, 220, 210 };
	invitationButton->SetRect(invitationRect);
	invitationButton->SetText(L"초대장");
	uiManager.AddUI(invitationButton);

	libraryButton = new UIButton;
	RECT libraryRect = { 300, 150, 480, 210 };
	libraryButton->SetRect(libraryRect);
	libraryButton->SetText(L"서고");
	uiManager.AddUI(libraryButton);
}

void LobbyScene::Finish()
{
	uiManager.Clear();

	lobbyBackGround = nullptr;
	invitationButton = nullptr;
	libraryButton = nullptr;
}

void LobbyScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void LobbyScene::Render(HDC hDC)
{
	RECT dest = backgroundRect;
	Renderer::DrawImage(hDC, lobbyBackGround, dest);
	uiManager.Render(hDC);
}

void LobbyScene::OnMouseDown(int x, int y)
{
	uiManager.OnLButtonDown(x, y);
}

void LobbyScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void LobbyScene::OnMouseUp(int x, int y)
{
	uiManager.OnLButtonUp(x, y);

	if (invitationButton != nullptr && invitationButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Invitation);
		return;
	}
	if (libraryButton != nullptr && libraryButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Library);
		return;
	}
}
