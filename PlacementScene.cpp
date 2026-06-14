#include "PlacementScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "PlayerData.h"
#include "Renderer.h"
#include "SoundManager.h"

PlacementScene::PlacementScene(SceneManager* manager, ResourceManager* resource)
    : sceneManager(manager), resourceManager(resource)
{
}

PlacementScene::~PlacementScene()
{
}

void PlacementScene::Enter(const RECT& rt)
{
    uiManager.Clear();
    stage = sceneManager->GetStageState();
    backGroundRt = rt;
    enemyCount = 0;
    allyCount = 0;
    selectedEnemy = 0;
    selectedAlly = 0;
    sedricUsesMiris = false;
    marichaUsesXiao = false;

    PlayerData* playerData = sceneManager->GetPlayerData();
    if (playerData != nullptr)
    {
        const CharacterData* sedric = playerData->GetCharacterById(2);
        const CharacterData* maricha = playerData->GetCharacterById(5);
        sedricUsesMiris =
            sedric != nullptr && sedric->corePage.id == 1102;
        marichaUsesXiao =
            maricha != nullptr && maricha->corePage.id == 1101;
    }

    for (int i = 0; i < MaxSelectionCount; ++i)
    {
        enemyButtons[i] = nullptr;
        allyButtons[i] = nullptr;
        enemyOverlays[i] = nullptr;
        allyOverlays[i] = nullptr;
        enemyButtonRt[i] = {};
        allyButtonRt[i] = {};
        enemyOverlaySrc[i] = {};
        allyOverlaySrc[i] = {};
        enemyOverlayDest[i] = {};
        allyOverlayDest[i] = {};
    }

    sedricMirisGumjiImages[0] =
        resourceManager->GetImage(L"SedricMirisGumji.base");
    sedricMirisGumjiImages[1] =
        resourceManager->GetImage(L"SedricMirisGumji.Eden");
    sedricMirisGumjiImages[2] =
        resourceManager->GetImage(L"SedricMirisGumji.Maxim");
    sedricMirisGumjiImages[3] =
        resourceManager->GetImage(L"SedricMirisGumji.Rolland");

    sedricMirisGumjiSrc[0] = { 0, 0, 904, 1740 };
    sedricMirisGumjiSrc[1] = { 0, 0, 496, 987 };
    sedricMirisGumjiSrc[2] = { 0, 0, 511, 990 };
    sedricMirisGumjiSrc[3] = { 0, 0, 480, 892 };

    sedricMirisXiaoImages[0] =
        resourceManager->GetImage(L"SedricMirisXiao.basePlacement");
    sedricMirisXiaoImages[1] =
        resourceManager->GetImage(L"SedricMirisXiao.base");
    sedricMirisXiaoImages[2] =
        resourceManager->GetImage(L"SedricMirisXiao.Eden");
    sedricMirisXiaoImages[3] =
        resourceManager->GetImage(L"SedricMirisXiao.Maricha");
    sedricMirisXiaoImages[4] =
        resourceManager->GetImage(L"SedricMirisXiao.Maxim");

    sedricMirisXiaoSrc[0] = { 0, 0, 1920, 1080 };
    sedricMirisXiaoSrc[1] = { 0, 0, 904, 1740 };
    sedricMirisXiaoSrc[2] = { 0, 0, 496, 987 };
    sedricMirisXiaoSrc[3] = { 0, 0, 510, 993 };
    sedricMirisXiaoSrc[4] = { 0, 0, 511, 990 };

    marichaBaseXiaoImages[0] =
        resourceManager->GetImage(L"MarichaBaseXiao.basePlacement");
    marichaBaseXiaoImages[1] =
        resourceManager->GetImage(L"MarichaBaseXiao.base");
    marichaBaseXiaoImages[2] =
        resourceManager->GetImage(L"MarichaBaseXiao.SedricMiris");
    marichaBaseXiaoImages[3] =
        resourceManager->GetImage(L"MarichaBaseXiao.Eden");
    marichaBaseXiaoImages[4] =
        resourceManager->GetImage(L"MarichaBaseXiao.Maxim");

    marichaBaseXiaoSrc[0] = { 0, 0, 1920, 1080 };
    marichaBaseXiaoSrc[1] = { 0, 0, 608, 1151 };
    marichaBaseXiaoSrc[2] = { 0, 0, 904, 1740 };
    marichaBaseXiaoSrc[3] = { 0, 0, 497, 987 };
    marichaBaseXiaoSrc[4] = { 0, 0, 511, 990 };

    allBaseXiaoImages[0] =
        resourceManager->GetImage(L"AllBaseXiao.basePlacement");
    allBaseXiaoImages[1] =
        resourceManager->GetImage(L"AllBaseXiao.Sedric");
    allBaseXiaoImages[2] =
        resourceManager->GetImage(L"AllBaseXiao.Maxim");
    allBaseXiaoImages[3] =
        resourceManager->GetImage(L"AllBaseXiao.Eden");
    allBaseXiaoImages[4] =
        resourceManager->GetImage(L"AllBaseXiao.Maricha");

    allBaseXiaoSrc[0] = { 0, 0, 1920, 1080 };
    allBaseXiaoSrc[1] = { 0, 0, 514, 987 };
    allBaseXiaoSrc[2] = { 0, 0, 513, 990 };
    allBaseXiaoSrc[3] = { 0, 0, 501, 987 };
    allBaseXiaoSrc[4] = { 0, 0, 608, 1151 };

    if (stage == StageState::Mouse)
    {
        placementScene = resourceManager->GetImage(L"placementMouse.bg");

        enemyCount = 3;
        enemyOverlays[1] = resourceManager->GetImage(L"LennyOverlay.bg");
        enemyOverlays[2] = resourceManager->GetImage(L"MangchiOverlay.bg");
        enemyOverlaySrc[1] = { 0, 0, 536, 1080 };
        enemyOverlaySrc[2] = { 0, 0, 537, 1080 };
        enemyOverlayDest[1] = { 0, 0, 536, 1080 };
        enemyOverlayDest[2] = { 0, 0, 537, 1080 };

        enemyButtonRt[0] = { 13, 70, 113, 283 };
        enemyButtonRt[1] = { 117, 70, 217, 283 };
        enemyButtonRt[2] = { 221, 70, 321, 283 };
    }
    else if (stage == StageState::Command)
    {
        placementScene = resourceManager->GetImage(L"placementCommand.bg");

        enemyCount = 4;
        allyCount = 4;

        enemyOverlays[1] = resourceManager->GetImage(L"GumjiSecond.bg");
        enemyOverlays[2] = resourceManager->GetImage(L"GumjiThird.bg");
        enemyOverlays[3] = resourceManager->GetImage(L"GumjiFour.bg");

        allyOverlays[0] = resourceManager->GetImage(L"Rolland.bg");
        allyOverlays[1] = resourceManager->GetImage(L"Sedric_Gumji.bg");
        allyOverlays[2] = resourceManager->GetImage(L"Maxim_Gumji.bg");
        allyOverlays[3] = resourceManager->GetImage(L"Eden_Gumji.bg");

        const RECT fullScreenRt = { 0, 0, 1920, 1080 };
        for (int i = 0; i < enemyCount; ++i)
        {
            enemyOverlaySrc[i] = fullScreenRt;
            enemyOverlayDest[i] = backGroundRt;
            allyOverlaySrc[i] = fullScreenRt;
            allyOverlayDest[i] = backGroundRt;
        }

        const RECT rollandPanelRt = { 1360, 0, 1920, 1030 };

        allyOverlaySrc[0] = { 0, 0, 483, 892 };
        allyOverlayDest[0] = rollandPanelRt;

        allyOverlaySrc[1] = { 0, 0, 734, 1400 };
        allyOverlayDest[1] = rollandPanelRt;

        allyOverlaySrc[2] = { 0, 0, 769, 1473 };
        allyOverlayDest[2] = rollandPanelRt;

        allyOverlaySrc[3] = { 0, 0, 784, 1456 };
        allyOverlayDest[3] = rollandPanelRt;

        enemyButtonRt[0] = { 14, 70, 116, 285 };
        enemyButtonRt[1] = { 119, 70, 221, 285 };
        enemyButtonRt[2] = { 224, 70, 326, 285 };
        enemyButtonRt[3] = { 329, 70, 431, 285 };

        allyButtonRt[0] = { 1383, 74, 1489, 286 };
        allyButtonRt[1] = { 1492, 74, 1597, 286 };
        allyButtonRt[2] = { 1600, 74, 1705, 286 };
        allyButtonRt[3] = { 1708, 74, 1813, 286 };
    }
    else if (stage == StageState::Xiao)
    {
        if (sedricUsesMiris && marichaUsesXiao)
        {
            placementScene = sedricMirisXiaoImages[0];
        }
        else if (sedricUsesMiris && !marichaUsesXiao)
        {
            placementScene = marichaBaseXiaoImages[0];
        }
        else
        {
            placementScene = allBaseXiaoImages[0];
        }

        enemyCount = 2;
        allyCount = 5;

        enemyOverlays[1] = resourceManager->GetImage(L"Miris.bg");
        enemyOverlaySrc[1] = { 0, 0, 590, 1151 };
        enemyOverlayDest[1] = { 0, 0, 535, 1020 };

        allyOverlays[1] = resourceManager->GetImage(L"Sedric_Xiao.bg");
        allyOverlays[2] = resourceManager->GetImage(L"Maxim_Xiao.bg");
        allyOverlays[3] = resourceManager->GetImage(L"Eden_Xiao.bg");
        allyOverlays[4] = resourceManager->GetImage(L"Maricha_Xiao.bg");

        const RECT rollandPanelRt = { 1392, 0, 1920, 1030 };
        for (int i = 1; i < allyCount; ++i)
        {
            allyOverlayDest[i] = rollandPanelRt;
        }

        allyOverlaySrc[1] = { 0, 0, 514, 987 };
        allyOverlaySrc[2] = { 0, 0, 512, 990 };
        allyOverlaySrc[3] = { 0, 0, 501, 987 };
        allyOverlaySrc[4] = { 0, 0, 508, 993 };

        enemyButtonRt[0] = { 14, 70, 117, 283 };
        enemyButtonRt[1] = { 120, 70, 221, 283 };

        allyButtonRt[0] = { 1384, 70, 1490, 283 };
        allyButtonRt[1] = { 1493, 70, 1598, 283 };
        allyButtonRt[2] = { 1601, 70, 1706, 283 };
        allyButtonRt[3] = { 1709, 70, 1814, 283 };
        allyButtonRt[4] = { 1817, 70, 1918, 283 };
    }

    startButton = new UIButton;
    startButtonRt = { 692, 21, 1224, 100 };
    startButton->SetRect(startButtonRt);
    uiManager.AddUI(startButton);

    quitButton = new UIButton;
    quitButtonRt = { 902, 990, 1016, 1023 };
    quitButton->SetRect(quitButtonRt);
    uiManager.AddUI(quitButton);

    for (int i = 0; i < enemyCount; ++i)
    {
        enemyButtons[i] = new UIButton;
        enemyButtons[i]->SetRect(enemyButtonRt[i]);
        uiManager.AddUI(enemyButtons[i]);
    }

    for (int i = 0; i < allyCount; ++i)
    {
        allyButtons[i] = new UIButton;
        allyButtons[i]->SetRect(allyButtonRt[i]);
        uiManager.AddUI(allyButtons[i]);
    }
}

void PlacementScene::Finish()
{
    uiManager.Clear();
    placementScene = nullptr;
    startButton = nullptr;
    quitButton = nullptr;

    for (int i = 0; i < MaxSelectionCount; ++i)
    {
        enemyButtons[i] = nullptr;
        allyButtons[i] = nullptr;
        enemyOverlays[i] = nullptr;
        allyOverlays[i] = nullptr;
    }

    for (int i = 0; i < 4; ++i)
    {
        sedricMirisGumjiImages[i] = nullptr;
    }

    for (int i = 0; i < 5; ++i)
    {
        sedricMirisXiaoImages[i] = nullptr;
        marichaBaseXiaoImages[i] = nullptr;
        allBaseXiaoImages[i] = nullptr;
    }
}

void PlacementScene::Update(DeltaTime deltaTime)
{

}

void PlacementScene::Render(HDC hDC)
{
    Renderer::DrawImage(hDC, placementScene, backGroundRt);

    if (selectedEnemy < enemyCount && enemyOverlays[selectedEnemy] != nullptr)
    {
        Renderer::DrawImageClip(hDC, enemyOverlays[selectedEnemy],
            enemyOverlaySrc[selectedEnemy], enemyOverlayDest[selectedEnemy]);
    }

    if (stage == StageState::Xiao && selectedAlly > 0)
    {
        DrawSelectedAllyOverlay(hDC);
    }
    else if (selectedAlly < allyCount &&
        allyOverlays[selectedAlly] != nullptr)
    {
        DrawSelectedAllyOverlay(hDC);
    }
}

void PlacementScene::DrawSelectedAllyOverlay(HDC hDC)
{
    CImage* image = allyOverlays[selectedAlly];
    RECT src = allyOverlaySrc[selectedAlly];
    RECT dest = allyOverlayDest[selectedAlly];

    if (stage == StageState::Command && sedricUsesMiris)
    {
        int imageIndex = 0;
        if (selectedAlly == 0) imageIndex = 3;
        else if (selectedAlly == 1) imageIndex = 0;
        else if (selectedAlly == 2) imageIndex = 2;
        else if (selectedAlly == 3) imageIndex = 1;

        image = sedricMirisGumjiImages[imageIndex];
        src = sedricMirisGumjiSrc[imageIndex];
        dest = { 1360, 0, 1920, 1030 };
    }
    else if (stage == StageState::Xiao &&
        sedricUsesMiris && marichaUsesXiao)
    {
        int imageIndex = 1;
        if (selectedAlly == 1) imageIndex = 1;
        else if (selectedAlly == 2) imageIndex = 4;
        else if (selectedAlly == 3) imageIndex = 2;
        else if (selectedAlly == 4) imageIndex = 3;

        image = sedricMirisXiaoImages[imageIndex];
        src = sedricMirisXiaoSrc[imageIndex];
    }
    else if (stage == StageState::Xiao &&
        sedricUsesMiris && !marichaUsesXiao)
    {
        int imageIndex = 2;
        if (selectedAlly == 1) imageIndex = 2;
        else if (selectedAlly == 2) imageIndex = 4;
        else if (selectedAlly == 3) imageIndex = 3;
        else if (selectedAlly == 4) imageIndex = 1;

        image = marichaBaseXiaoImages[imageIndex];
        src = marichaBaseXiaoSrc[imageIndex];
    }
    else if (stage == StageState::Xiao &&
        !sedricUsesMiris && !marichaUsesXiao &&
        selectedAlly > 0)
    {
        image = allBaseXiaoImages[selectedAlly];
        src = allBaseXiaoSrc[selectedAlly];
    }

    if (image != nullptr)
    {
        Renderer::DrawImageClip(hDC, image, src, dest);
    }
}

void PlacementScene::OnMouseDown(int x, int y)
{
    uiManager.OnLButtonDown(x, y);
}

void PlacementScene::OnMouseMove(int x, int y)
{
    uiManager.OnMouseMove(x, y);
}

void PlacementScene::OnMouseUp(int x, int y)
{
    uiManager.OnLButtonUp(x, y);

    if (startButton != nullptr && startButton->ConsumeClick())
    {
        if (sceneManager->GetSoundManager() != nullptr)
        {
            sceneManager->GetSoundManager()->Play(L"Asset\\Audio\\Ui_Invite.ogg");
        }
        sceneManager->ChangeScene(SceneType::Battle);
        return;
    }

    if (quitButton != nullptr && quitButton->ConsumeClick())
    {
        sceneManager->ChangeScene(SceneType::Invitation);
        return;
    }

    for (int i = 0; i < enemyCount; ++i)
    {
        if (enemyButtons[i] != nullptr && enemyButtons[i]->ConsumeClick())
        {
            selectedEnemy = i;
            return;
        }
    }

    for (int i = 0; i < allyCount; ++i)
    {
        if (allyButtons[i] != nullptr && allyButtons[i]->ConsumeClick())
        {
            selectedAlly = i;
            return;
        }
    }
}
