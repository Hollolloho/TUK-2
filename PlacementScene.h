#pragma once

#include "Common.h"
#include "Scene.h"
#include "UIManager.h"
#include "UIButton.h"

class SceneManager;
class ResourceManager;

class PlacementScene : public Scene
{
private:
    static constexpr int MaxSelectionCount = 5;

    SceneManager* sceneManager;
    ResourceManager* resourceManager;
    UIManager uiManager;

    CImage* placementScene = nullptr;
    RECT backGroundRt{};

    UIButton* startButton = nullptr;
    RECT startButtonRt{};
    UIButton* quitButton = nullptr;
    RECT quitButtonRt{};

    UIButton* enemyButtons[MaxSelectionCount]{};
    UIButton* allyButtons[MaxSelectionCount]{};
    CImage* enemyOverlays[MaxSelectionCount]{};
    CImage* allyOverlays[MaxSelectionCount]{};
    RECT enemyButtonRt[MaxSelectionCount]{};
    RECT allyButtonRt[MaxSelectionCount]{};
    RECT enemyOverlaySrc[MaxSelectionCount]{};
    RECT allyOverlaySrc[MaxSelectionCount]{};
    RECT enemyOverlayDest[MaxSelectionCount]{};
    RECT allyOverlayDest[MaxSelectionCount]{};

    CImage* sedricMirisGumjiImages[4]{};
    RECT sedricMirisGumjiSrc[4]{};
    CImage* sedricMirisXiaoImages[5]{};
    RECT sedricMirisXiaoSrc[5]{};
    CImage* marichaBaseXiaoImages[5]{};
    RECT marichaBaseXiaoSrc[5]{};
    CImage* allBaseXiaoImages[5]{};
    RECT allBaseXiaoSrc[5]{};

    bool sedricUsesMiris = false;
    bool marichaUsesXiao = false;

    int enemyCount = 0;
    int allyCount = 0;
    int selectedEnemy = 0;
    int selectedAlly = 0;

    StageState stage = StageState::None;

    void DrawSelectedAllyOverlay(HDC hDC);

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
