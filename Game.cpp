#include "Game.h"

void Game::Init(HWND hWnd)
{
    this->hWnd = hWnd;
    GetClientRect(hWnd, &clientRect);

    resourceManager.LoadAll();
    gameDataManager.LoadAll();
    InitPlayerData();

    if (soundManager.Init())
    {
        soundManager.LoadBgm(SoundState::Lobby, "Sound\\Lobby.mp3");
    }

    settingOverlay.Init(
        &resourceManager,
        &soundManager,
        &sceneManager,
        hWnd,
        clientRect
    );

    sceneManager.Init(
        clientRect,
        &resourceManager,
        &gameDataManager,
        &playerData,
        &soundManager,
        &settingOverlay
    );
}

void Game::Finish()
{
    sceneManager.Finish();
    resourceManager.Clear();
}

void Game::InitPlayerData()
{
    playerData.Clear();

    CorePageData* basicPage = gameDataManager.GetCorePage(1);

    CharacterData librarian;
    librarian.id = 1;
    librarian.name = L"Basic Librarian";
    librarian.team = Team::Ally;

    if (basicPage != nullptr)
    {
        librarian.corePage = *basicPage;
    }

    playerData.AddCharacter(librarian);
}

void Game::Update(DeltaTime deltaTime)
{
    inputManager.Update();
    soundManager.Update();
    sceneManager.Update(deltaTime);
}

void Game::Render(HDC hdc)
{
    sceneManager.Render(hdc);
}

void Game::OnMouseDown(int x, int y)
{
    sceneManager.OnMouseDown(x, y);
}

void Game::OnMouseUp(int x, int y)
{
    sceneManager.OnMouseUp(x, y);
}

void Game::OnRightMouseDown(int x, int y)
{
    sceneManager.OnRightMouseDown(x, y);
}

void Game::OnMouseMove(int x, int y)
{
    sceneManager.OnMouseMove(x, y);
}

void Game::OnKeyDown(WPARAM key)
{
    sceneManager.OnKeyDown(key);
}

CImage* Game::GetImage(const std::wstring& key)
{
    return resourceManager.GetImage(key);
}
