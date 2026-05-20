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
}

void LibraryScene::Finish()
{
	libraryBackGround = nullptr;
}

void LibraryScene::Update(DeltaTime deltaTime)
{
	(void)deltaTime;
}

void LibraryScene::Render(HDC hDC)
{
	Renderer::DrawImage(hDC, libraryBackGround, backgroundRect);
}

void LibraryScene::OnMouseDown(int x, int y)
{
	(void)x;
	(void)y;
}

void LibraryScene::OnMouseMove(int x, int y)
{
	(void)x;
	(void)y;
}

void LibraryScene::OnMouseUp(int x, int y)
{
	(void)x;
	(void)y;
}
