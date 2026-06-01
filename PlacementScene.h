#pragma once

#include "Common.h"
#include "Scene.h"
#include "UIManager.h"
#include "UIButton.h"

class SceneManager;
class ResourceManager;

enum class AllyOverlay
{
    First,
    Second
};

enum class EnemyOverlay
{
    Peat,
    Reni,
    Hammer
};

class PlacementScene : public Scene
{
private:
    SceneManager* sceneManager;
    ResourceManager* resourceManager;
    UIManager uiManager;

    CImage* placementScene = nullptr;
    CImage* selectCharacter = nullptr;
    RECT backGroundRt{};
    RECT selectCharRt{};

    //시작 버튼
    UIButton* startButton = nullptr;
    RECT startButtonRt{};
    //나가기 버튼
    UIButton* quitButton = nullptr;
    RECT quitButtonRt{};

    // 적 선택
    UIButton* peatButton = nullptr;
    UIButton* reniButton = nullptr;
    UIButton* hammerButton = nullptr;

    RECT enemyRt[3]{};

    // 아군 캐릭터 선택
    UIButton* rollandButton = nullptr;
    UIButton* secondAllyButton = nullptr;
    
    RECT allyRt[2]{};

    // 책장 선택 RECT
    RECT characterBook{};

    //상태 변화
    AllyOverlay allyOverlay = AllyOverlay::First;
    EnemyOverlay enemyOverlay = EnemyOverlay::Peat;
    StageState stage = StageState::None;

    float duration = 0.6f;
    float t = 0.0f;
    float elapsedTime = 0.0f;

public:
    PlacementScene(SceneManager* manager, ResourceManager* resource);
    ~PlacementScene();

    void Enter(const RECT& rt) override;
    void Finish() override;
    void Update(DeltaTime deltaTime) override;
    void Render(HDC hDC) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseUp(int x, int y) override;
};
