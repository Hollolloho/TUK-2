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
	RECT lobbyRt = { 22, 512, 170, 577 };
	lobbyButton->SetRect(lobbyRt);
	lobbyButton->SetText(L"로비");
	lobbyButton->SetVisible(true);
	uiManager.AddUI(lobbyButton);

	invitationButton = new UIButton;
	RECT invitationRt = { 22, 330, 213, 395 };
	invitationButton->SetRect(invitationRt);
	invitationButton->SetText(L"초대장");
	invitationButton->SetVisible(true);
	uiManager.AddUI(invitationButton);

}

void LibraryScene::Finish()
{
	libraryBackGround = nullptr;
	uiManager.Clear();
	lobbyButton = nullptr;
	invitationButton = nullptr;
	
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

void LibraryScene::OnKeyDown(WPARAM key)
{
	if (key == VK_ESCAPE)
	{
		sceneManager->ChangeScene(SceneType::Lobby);
	}
}

