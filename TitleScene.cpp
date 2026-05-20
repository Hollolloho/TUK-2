#include "TitleScene.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "Renderer.h"
#include "UIButton.h"

TitleScene::TitleScene(SceneManager* manager, ResourceManager* resource) 
    : sceneManager(manager), resourceManager(resource)
{
}

TitleScene::~TitleScene()
{
   
}

void TitleScene::Enter(const RECT& clientRect)
{
    backGroundRect = clientRect;

    titleBackground = resourceManager->GetImage(L"title.bg");

    newGame = new UIButton;
    RECT newGameRt{ 322, 184, 422, 311 };
    newGame->SetRect(newGameRt);
    uiManager.AddUI(newGame);
}

void TitleScene::Finish()
{
    titleBackground = nullptr;
}

void TitleScene::Update(DeltaTime deltaTime)
{
    (void)deltaTime;
}

void TitleScene::Render(HDC hdc)
{
    Renderer::DrawImage(hdc, titleBackground, backGroundRect);
}

void TitleScene::OnMouseMove(int x, int y)
{
    uiManager.OnMouseMove(x, y);
}

void TitleScene::OnMouseDown(int x, int y)
{
    uiManager.OnLButtonDown(x, y);
}

void TitleScene::OnMouseUp(int x, int y)
{
    uiManager.OnLButtonUp(x, y);
    if (newGame != nullptr && newGame->ConsumeClick())
    {
        sceneManager->ChangeScene(SceneType::Lobby);
        return;
    }
    
}
