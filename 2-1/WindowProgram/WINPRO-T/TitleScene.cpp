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
    RECT newGameRt{ 470, 347, 570, 462 };
    newGame->SetRect(newGameRt);
    uiManager.AddUI(newGame);

    quitButton = new UIButton;
    RECT quitButtonRt{1355, 586, 1455, 695};
    quitButton->SetRect(quitButtonRt);
    uiManager.AddUI(quitButton);
}

void TitleScene::StartAnimation(TitleState nextState)
{
    if (nextState == state) { return; }

    state = nextState;

    getGameFrame.clear();

    currentFrameIndex = 0;
    frameElapsedTime = 0.0f;

    if (state == TitleState::NewGame)
    {
        for (int i = 1; i <= 8; ++i)
        {
            std::wstring key = L"startGame" + std::to_wstring(i) + L".bg";
            getGameFrame.push_back(resourceManager->GetImage(key));
        }
    }
    else if (state == TitleState::Quit)
    {
        for (int i = 1; i <= 8; ++i)
        {
            std::wstring key = L"quitGame" + std::to_wstring(i) + L".bg";
            getGameFrame.push_back(resourceManager->GetImage(key));
        }
    }

    if (getGameFrame.empty())
    {
        state = TitleState::None;
    }
}

void TitleScene::Finish()
{
    titleBackground = nullptr;
    getGameFrame.clear();
    currentFrameIndex = 0;
    frameElapsedTime = 0.0f;
    uiManager.Clear();
}

void TitleScene::Update(DeltaTime deltaTime)
{
    constexpr DeltaTime frameInterval = 0.08f;

    if (getGameFrame.empty())
    {
        return;
    }

    frameElapsedTime += deltaTime;

    while (frameElapsedTime >= frameInterval)
    {
        frameElapsedTime -= frameInterval;

        if (currentFrameIndex < static_cast<int>(getGameFrame.size()) - 1)
        {
            ++currentFrameIndex;
        }
        else
        {
            break;
        }
    }
}

void TitleScene::Render(HDC hdc)
{
    Renderer::DrawImage(hdc, titleBackground, backGroundRect);

    if (!getGameFrame.empty())
    {
        Renderer::DrawImage(hdc, getGameFrame[currentFrameIndex], backGroundRect);
    }


}

void TitleScene::OnMouseMove(int x, int y)
{
    uiManager.OnMouseMove(x, y);

    if (newGame != nullptr && newGame->GetState() == ButtonState::Hover)
    {
        StartAnimation(TitleState::NewGame);
        return;
    }
    if (quitButton != nullptr && quitButton->GetState() == ButtonState::Hover)
    {
        StartAnimation(TitleState::Quit);
        return;
    }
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
    if (quitButton != nullptr && quitButton->ConsumeClick())
    {
        PostQuitMessage(0);
        return;
    }

}
