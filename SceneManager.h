#pragma once

#include "Common.h"
#include "Scene.h"

class ResourceManager;
class GameDataManager;
struct PlayerData;

class SceneManager
{
private:
    Scene* currentScene = nullptr;
    ResourceManager* resourceManager = nullptr;
    StageState currentState = StageState::None;
    GameDataManager* gameDataManager = nullptr;
    PlayerData* playerData = nullptr;
    RECT clientRect{};

public:
   
    void Init(const RECT& rt, ResourceManager* resourceManager, GameDataManager* gameDataManager, PlayerData* playerData);
    void ChangeScene(SceneType type);

    ResourceManager* GetResourceManager();
    GameDataManager* GetGameDataManager();
    PlayerData* GetPlayerData();

    void Update(DeltaTime deltaTime);
    void Render(HDC hDC);

    void OnMouseDown(int x, int y);
    void OnMouseUp(int x, int y);
    void OnMouseMove(int x, int y);
    void OnKeyDown(WPARAM wParam);

    void SetStageState(StageState state) { currentState = state; };
    StageState GetStageState() const { return currentState; };
};
