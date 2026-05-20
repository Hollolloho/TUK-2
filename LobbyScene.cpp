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
}

void LobbyScene::Finish()
{
	lobbyBackGround = nullptr;
}

void LobbyScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void LobbyScene::Render(HDC hDC)
{
	RECT dest = backgroundRect;
	Renderer::DrawImage(hDC, lobbyBackGround, dest);
}

void LobbyScene::OnMouseDown(int x, int y)
{
	(void)x;
	(void)y;
}

void LobbyScene::OnMouseMove(int x, int y)
{
	(void)x;
	(void)y;
}

void LobbyScene::OnMouseUp(int x, int y)
{
	(void)x;
	(void)y;
}
