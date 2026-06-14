#include "SceneManager.h"
#include "ResourceManager.h"
#include "GameDataManager.h"
#include "SoundManager.h"
#include "SettingOverlay.h"
#include "PlayerData.h"
#include "TitleScene.h"
#include "LobbyScene.h"
#include "InvitationScene.h"
#include "LibraryScene.h"
#include "PlacementScene.h"
#include "BattleScene.h"


void SceneManager::Init(
    const RECT& rt,
    ResourceManager* resourceManager,
    GameDataManager* gameDataManager,
    PlayerData* playerData,
    SoundManager* soundManager,
    SettingOverlay* settingOverlay
)
{
    clientRect = rt;
    this->resourceManager = resourceManager;
    this->gameDataManager = gameDataManager;
    this->playerData = playerData;
    this->soundManager = soundManager;
    this->settingOverlay = settingOverlay;
    ChangeScene(SceneType::Title);
}

void SceneManager::Finish()
{
    if (currentScene != nullptr)
    {
        currentScene->Finish();
        delete currentScene;
        currentScene = nullptr;
    }
}

ResourceManager* SceneManager::GetResourceManager()
{
    return resourceManager;
}

GameDataManager* SceneManager::GetGameDataManager()
{
    return gameDataManager;
}

SoundManager* SceneManager::GetSoundManager()
{
    return soundManager;
}

PlayerData* SceneManager::GetPlayerData()
{
    return playerData;
}

SettingOverlay* SceneManager::GetSetting()
{
    return settingOverlay;
}

void SceneManager::ChangeScene(SceneType type)
{
    if (currentScene)
    {
        currentScene->Finish();
        delete currentScene;
        currentScene = nullptr;
    }

    switch (type)
    {
    case SceneType::Title:
        currentScene = new TitleScene(this, resourceManager);
        break;
    case SceneType::Lobby:
        currentScene = new LobbyScene(this, resourceManager);
        break;
    case SceneType::Invitation:
        currentScene = new InvitationScene(this, resourceManager);
        break;
    case SceneType::Library:
        currentScene = new LibraryScene(this, resourceManager);
        break;
    case SceneType::Placement:
        currentScene = new PlacementScene(this, resourceManager);
        break;
    case SceneType::Battle:
        currentScene = new BattleScene(this, resourceManager, currentState);
        break;
    }
    
    if (soundManager != nullptr)
    {
        switch (type)
        {
        case SceneType::Lobby:
        case SceneType::Invitation:
        case SceneType::Library:
        case SceneType::Placement:
            soundManager->ChangeState(SoundState::Lobby);
            break;
        case SceneType::Battle:
            soundManager->ChangeState(SoundState::Battle);
            break;
        case SceneType::Title:
        case SceneType::Result:
            soundManager->ChangeState(SoundState::None);
            break;
        }
    }

    if (currentScene)
    {
        currentScene->Enter(clientRect);
    }
}

void SceneManager::Update(DeltaTime deltaTime)
{
    if (settingOverlay != nullptr && settingOverlay->isVisible())
    {
        settingOverlay->Update(deltaTime);
    }
    else if (currentScene)
    {
        currentScene->Update(deltaTime);
    }
}

void SceneManager::Render(HDC hDC)
{
    if (currentScene)
    {
        currentScene->Render(hDC);
    }

    if (settingOverlay != nullptr)
    {
        settingOverlay->Render(hDC);
    }
}

void SceneManager::OnMouseDown(int x, int y)
{
    if (soundManager != nullptr && dynamic_cast<BattleScene*>(currentScene) == nullptr)
    {
        soundManager->Play(L"Asset\\Audio\\Ui_Click.ogg");
    }
    if (settingOverlay != nullptr && settingOverlay->isVisible())
    {
        settingOverlay->OnMouseDown(x, y);
    }
    else if (currentScene)
    {
        currentScene->OnMouseDown(x, y);
    }
}

void SceneManager::OnMouseUp(int x, int y)
{
    if (settingOverlay != nullptr && settingOverlay->isVisible())
    {
        settingOverlay->OnMouseUp(x, y);
    }
    else if (currentScene != nullptr)
    {
        currentScene->OnMouseUp(x, y);
    }
}

void SceneManager::OnRightMouseDown(int x, int y)
{
    if (soundManager != nullptr && dynamic_cast<BattleScene*>(currentScene) == nullptr)
    {
        soundManager->Play(L"Asset\\Audio\\Ui_Cancel.ogg");
    }
    if (currentScene != nullptr)
    {
        currentScene->OnRightMouseDown(x, y);
    }
}

void SceneManager::OnMouseMove(int x, int y)
{
    if (settingOverlay != nullptr && settingOverlay->isVisible())
    {
        settingOverlay->OnMouseMove(x, y);
    }
    else if (currentScene)
    {
        currentScene->OnMouseMove(x, y);
    }
}

void SceneManager::OnKeyDown(WPARAM wParam)
{
    if (wParam == VK_ESCAPE && settingOverlay != nullptr)
    {
        if (settingOverlay->isVisible())
        {
            settingOverlay->OnKeyDown(wParam);
        }
        else
        {
            settingOverlay->Open();
        }
        return;
    }

    if (settingOverlay != nullptr && settingOverlay->isVisible())
    {
        settingOverlay->OnKeyDown(wParam);
    }
    else if (currentScene != nullptr)
    {
        currentScene->OnKeyDown(wParam);
    }
}
