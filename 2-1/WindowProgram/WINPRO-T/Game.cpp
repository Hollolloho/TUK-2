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
    CorePageData* mirisPage = gameDataManager.GetCorePage(1102);
    CorePageData* xiaoPage = gameDataManager.GetCorePage(1101);

    CharacterData sedric;
    sedric.id = 2;
    sedric.name = L"Sedric";
    sedric.team = Team::Ally;
    if (mirisPage != nullptr)
    {
        sedric.corePage = *mirisPage;
    }
    else if (basicPage != nullptr)
    {
        sedric.corePage = *basicPage;
    }
    playerData.AddCharacter(sedric);

    CharacterData maricha;
    maricha.id = 5;
    maricha.name = L"Maricha";
    maricha.team = Team::Ally;
    if (xiaoPage != nullptr)
    {
        maricha.corePage = *xiaoPage;
    }
    else if (basicPage != nullptr)
    {
        maricha.corePage = *basicPage;
    }
    playerData.AddCharacter(maricha);
}

void Game::Update(DeltaTime deltaTime)
{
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
