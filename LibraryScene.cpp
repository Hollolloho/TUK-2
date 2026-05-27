#include "LibraryScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "Renderer.h"

LibraryScene::LibraryScene(SceneManager* manager, ResourceManager* resource)
	: sceneManager(manager), resourceManager(resource)
{
}

LibraryScene::~LibraryScene()
{
}

void LibraryScene::Enter(const RECT& clientRect)
{
	backgroundRect = clientRect;

	libraryBackGround = resourceManager->GetImage(L"library.bg");

	lobbyButton = new UIButton;
	RECT lobbyRect = { 17, 174, 75, 234 };
	lobbyButton->SetRect(lobbyRect);
	lobbyButton->SetText(L"로비");
	uiManager.AddUI(lobbyButton);

	invitationButton = new UIButton;
	RECT invitationRect = { 17, 414, 75, 474 };
	invitationButton->SetRect(invitationRect);
	invitationButton->SetText(L"초대장");
	uiManager.AddUI(invitationButton);
}

void LibraryScene::Finish()
{
	uiManager.Clear();

	lobbyButton = nullptr;
	invitationButton = nullptr;
	libraryBackGround = nullptr;
}

void LibraryScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void LibraryScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, libraryBackGround, backgroundRect);
	uiManager.Render(hDC);
}

void LibraryScene::OnMouseDown(int x, int y)
{
	uiManager.OnLButtonDown(x, y);
}

void LibraryScene::OnMouseMove(int x, int y)
{
	uiManager.OnMouseMove(x, y);
}

void LibraryScene::OnMouseUp(int x, int y)
{
	uiManager.OnLButtonUp(x, y);

	if (lobbyButton != nullptr && lobbyButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Lobby);
		return;
	}

	if (invitationButton != nullptr && invitationButton->ConsumeClick())
	{
		sceneManager->ChangeScene(SceneType::Invitation);
		return;
	}
}
