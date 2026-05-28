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
	RECT invitationRt = { 22, 330, 213, 395 };
	invitationButton->SetRect(invitationRt);
	invitationButton->SetText(L"초대장");
	invitationButton->SetVisible(true);
	uiManager.AddUI(invitationButton);

	bookButton = new UIButton;
	RECT bookRt = { 22, 424, 224, 487 };
	bookButton->SetRect(bookRt);
	bookButton->SetText(L"책 연소");
	bookButton->SetVisible(true);
	uiManager.AddUI(bookButton);

	libraryButton = new UIButton;
	RECT libraryRt = { 22, 514, 169, 580 };
	libraryButton->SetRect(libraryRt);
	libraryButton->SetText(L"서고");
	libraryButton->SetVisible(true);
	uiManager.AddUI(libraryButton);
}

void LobbyScene::Finish()
{
	lobbyBackGround = nullptr;
	uiManager.Clear();
	invitationButton = nullptr;
	bookButton = nullptr;
	libraryButton = nullptr;
}

void LobbyScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void LobbyScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, lobbyBackGround, backgroundRect);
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
	if (bookButton != nullptr && bookButton->ConsumeClick())
	{
		//sceneManager->ChangeScene(SceneType::)
		return;
	}
	if (libraryButton != nullptr && libraryButton->ConsumeClick())
	{	
		sceneManager->ChangeScene(SceneType::Library);
	}
}
