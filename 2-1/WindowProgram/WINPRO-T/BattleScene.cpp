#include "BattleScene.h"
#include "SceneManager.h"
#include "SoundManager.h"
#include "ResourceManager.h"
#include "Renderer.h"

#include <cmath>
#include <algorithm>
#include <climits>
#include <cwchar>
#include <filesystem>
#include <gdiplus.h>
#include <memory>

namespace
{
    constexpr bool kUseImpactPause = true;

    std::wstring GetXiaoTaotieFramePath(int frameIndex)
    {
        wchar_t fileName[32]{};
        std::swprintf(
            fileName,
            sizeof(fileName) / sizeof(fileName[0]),
            L"frame_%03d.png",
            frameIndex);

        const std::filesystem::path preferred =
            std::filesystem::path(L"effect\\xiao_taotie") / fileName;
        if (std::filesystem::exists(preferred))
        {
            return preferred.wstring();
        }
        return (std::filesystem::path(L"test\\XiaoTaotieFrames") / fileName).wstring();
    }

    std::wstring GetXiaoPoFramePath(int frameIndex)
    {
        wchar_t fileName[32]{};
        std::swprintf(
            fileName,
            sizeof(fileName) / sizeof(fileName[0]),
            L"frame_%03d.png",
            frameIndex);
        return (std::filesystem::path(L"test\\XiaoPoFrames") / fileName).wstring();
    }
}
BattleScene::BattleScene(
    SceneManager* manager,
    ResourceManager* resource,
    StageState selectedStage)
    : sceneManager(manager),
      resourceManager(resource)
{
    switch (selectedStage)
    {
    case StageState::Command:
        stagePreset = BattleStagePreset::IndexProselytes;
        break;
    case StageState::Xiao:
        stagePreset = BattleStagePreset::XiaoAndMiris;
        break;
    case StageState::Mouse:
    case StageState::None:
    default:
        stagePreset = BattleStagePreset::Rats;
        break;
    }
}

void BattleScene::Enter(const RECT& rt)
{
    backgroundRect = rt;
    currentBattleBgmTier = -1;
    int centerX = (rt.left + rt.right) / 2;
    clashButtonRect = { centerX - 72, rt.top + 2, centerX + 72, rt.top + 116 };
    battleBackground = resourceManager->GetImage(L"battle.bg");
    cardImage = resourceManager->GetImage(L"ui.card");
    diceImage = resourceManager->GetImage(L"ui.dice");
    speedDiceImage = resourceManager->GetImage(L"ui.speeddice");
    enemySpeedDiceImage = resourceManager->GetImage(L"ui.enemy.speeddice");
    allyDiceOffImage = resourceManager->GetImage(L"ui.dice.ally.off");
    allyDiceOnImage = resourceManager->GetImage(L"ui.dice.ally.on");
    enemyDiceOffImage = resourceManager->GetImage(L"ui.dice.enemy.off");
    enemyDiceOnImage = resourceManager->GetImage(L"ui.dice.enemy.on");
    allyBattlePageUiImage = resourceManager->GetImage(L"ui.battlepage.ally");
    enemyBattlePageUiImage = resourceManager->GetImage(L"ui.battlepage.enemy");
    battleCardDetailImage = resourceManager->GetImage(L"ui.battlecard.detail");
    battleCardBaseImage = resourceManager->GetImage(L"ui.battlecard.base");
    battleCardArtImage = resourceManager->GetImage(L"ui.battlecard.art.roland6");
    for (int i = 0; i <= 9; ++i)
    {
        numberImages[i] = resourceManager->GetImage(L"ui.number." + std::to_wstring(i));
    }
    hpBaseAllyImage = resourceManager->GetImage(L"ui.hpbase.ally");
    hpBaseEnemyImage = resourceManager->GetImage(L"ui.hpbase.enemy");
    battleFrameImage = resourceManager->GetImage(L"ui.battle.frame");
    battleFrameOnImage = resourceManager->GetImage(L"ui.battle.frame.on");
    clashButtonImage = resourceManager->GetImage(L"ui.clash.button");
    actStartImage = resourceManager->GetImage(L"ui.act.start");
    actVictoryImage = resourceManager->GetImage(L"ui.act.victory");
    actDefeatImage = resourceManager->GetImage(L"ui.act.defeat");

    int screenWidth = rt.right - rt.left;
    int screenHeight = rt.bottom - rt.top;
    int titleHeight = screenHeight * 9 / 100;
    int subtitleHeight = screenHeight * 4 / 100;
    if (titleHeight < 36) titleHeight = 36;
    if (subtitleHeight < 18) subtitleHeight = 18;

    cachedTitleFont = CreateFont(
        titleHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");
    cachedSubtitleFont = CreateFont(
        subtitleHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arita Buri KR");

    HDC tempHDC = GetDC(NULL);
    cachedDimDC = CreateCompatibleDC(tempHDC);
    cachedDimBitmap = CreateCompatibleBitmap(tempHDC, screenWidth, screenHeight);
    ReleaseDC(NULL, tempHDC);

    cachedOldDimBitmap = (HBITMAP)SelectObject(cachedDimDC, cachedDimBitmap);
    HBRUSH dimBrush = CreateSolidBrush(RGB(0, 0, 0));
    RECT dimRect = { 0, 0, screenWidth, screenHeight };
    FillRect(cachedDimDC, &dimRect, dimBrush);
    DeleteObject(dimBrush);

    SetupStage();
    UpdateBattleBgm();
}

void BattleScene::Finish()
{
    SoundManager* soundManager = sceneManager->GetSoundManager();
    if (soundManager != nullptr)
    {
        soundManager->StopBgm();
    }
    Renderer::ClearCachedResources();

    if (cachedDimDC != nullptr)
    {
        SelectObject(cachedDimDC, cachedOldDimBitmap);
        DeleteObject(cachedDimBitmap);
        DeleteDC(cachedDimDC);
        cachedDimDC = nullptr;
        cachedDimBitmap = nullptr;
        cachedOldDimBitmap = nullptr;
    }
    if (cachedTitleFont != nullptr)
    {
        DeleteObject(cachedTitleFont);
        cachedTitleFont = nullptr;
    }
    if (cachedSubtitleFont != nullptr)
    {
        DeleteObject(cachedSubtitleFont);
        cachedSubtitleFont = nullptr;
    }

    battleBackground = nullptr;
    cardImage = nullptr;
    diceImage = nullptr;
    speedDiceImage = nullptr;
    enemySpeedDiceImage = nullptr;
    allyDiceOffImage = nullptr;
    allyDiceOnImage = nullptr;
    enemyDiceOffImage = nullptr;
    enemyDiceOnImage = nullptr;
    allyBattlePageUiImage = nullptr;
    enemyBattlePageUiImage = nullptr;
    battleCardDetailImage = nullptr;
    battleCardBaseImage = nullptr;
    battleCardArtImage = nullptr;
    for (CImage*& numberImage : numberImages)
    {
        numberImage = nullptr;
    }
    hpBaseAllyImage = nullptr;
    hpBaseEnemyImage = nullptr;
    battleFrameImage = nullptr;
    battleFrameOnImage = nullptr;
    clashButtonImage = nullptr;
    actStartImage = nullptr;
    actVictoryImage = nullptr;
    actDefeatImage = nullptr;
    battleEffects.clear();
    allies.clear();
    enemies.clear();
}

void BattleScene::Update(DeltaTime deltaTime)
{
    for (BattleUnit& ally : allies)
    {
        ally.cheatInvincible = cheatModeEnabled;
        if (cheatModeEnabled)
        {
            ally.hp = ally.maxHp;
            ally.stagger = ally.maxStagger;
            ally.staggeredTurns = 0;
            ally.light = ally.maxLight;
        }
    }
    UpdateBattleBgm();
    UpdateBattleCinematic(deltaTime);
    UpdateXiaoBattleState();

    if (kUseImpactPause && hitStopRemaining > 0.0f)
    {
        hitStopRemaining = (std::max)(0.0f, hitStopRemaining - deltaTime);
        return;
    }

    for (BattleUnit& ally : allies)
    {
        ally.UpdateDeathAnimation(deltaTime);
    }
    for (BattleUnit& enemy : enemies)
    {
        enemy.UpdateDeathAnimation(deltaTime);
    }

    if (actOverlayType == ActOverlayType::Start)
    {
        actOverlayTimer += deltaTime;
        if (actOverlayTimer >= 1.2f)
        {
            actOverlayType = ActOverlayType::None;
            isActOverlayBlocking = false;
        }
    }
    if (staggerPopupVisible)
    {
        staggerPopupTimer -= deltaTime;
        if (staggerPopupTimer <= 0.0f)
        {
            staggerPopupVisible = false;
            staggerPopupTimer = 0.0f;
        }
    }

    UpdateClashAnimation(deltaTime);
    UpdateBattleEffects(deltaTime);
}

void BattleScene::Render(HDC hdc)
{
    SetStretchBltMode(hdc, HALFTONE);
    SetBrushOrgEx(hdc, 0, 0, nullptr);

    bool cameraApplied = BeginBattleCamera(hdc);

    Renderer::DrawImage(hdc, battleBackground, backgroundRect);

    std::vector<const BattleUnit*> renderUnits;
    for (const BattleUnit& ally : allies)
    {
        renderUnits.push_back(&ally);
    }
    for (const BattleUnit& enemy : enemies)
    {
        renderUnits.push_back(&enemy);
    }
    std::sort(renderUnits.begin(), renderUnits.end(), [](const BattleUnit* a, const BattleUnit* b)
        {
            return a->position.y < b->position.y;
        });

    for (const BattleUnit* unit : renderUnits)
    {
        if (isReturningToHome || !unit->IsVisibleOnField())
        {
            continue;
        }
        DrawUnitBase(hdc, *unit);
        DrawUnitSprite(hdc, *unit);
    }
    if (viewState == BattleViewState::Planning)
    {
        for (const BattleUnit* unit : renderUnits)
        {
            DrawUnitBattleHud(hdc, *unit);
            DrawSpeedDice(hdc, *unit);
        }
    }

    if (viewState == BattleViewState::Planning)
    {
        DrawTargetArrow(hdc);
    }
    if (viewState == BattleViewState::Planning)
    {
        DrawSpeedDicePagePopup(hdc);
    }
    if (!isClashAnimating ||
        !activeActionValid ||
        activeAction.actorPageRuntime.IsAreaAttack() ||
        (viewState == BattleViewState::MovingToClash && !hasArrivedForActiveAction))
    {
        DrawBattleEffects(hdc);
    }

    EndBattleCamera(hdc, cameraApplied);

    DrawBattleCinematic(hdc);
    DrawClashOverlay(hdc);
    DrawTopBattleFrame(hdc);
    if (viewState == BattleViewState::Planning)
    {
        DrawClashButton(hdc);
    }

    int enemyStatusX = 28;
    int allyStatusX = backgroundRect.right - 278;
    constexpr int statusPanelGap = 66;
    int statusY = backgroundRect.bottom - 86 - (int)enemies.size() * statusPanelGap;
    if (statusY < 124)
    {
        statusY = 124;
    }

    if (viewState == BattleViewState::Planning)
    {
        SetTextColor(hdc, RGB(190, 170, 135));
        for (int i = 0; i < (int)enemies.size(); ++i)
        {
            DrawUnit(hdc, enemies[i], enemyStatusX, statusY + i * statusPanelGap);
        }

        int allyStatusY = backgroundRect.bottom - 86 - (int)allies.size() * statusPanelGap;
        if (allyStatusY < 124)
        {
            allyStatusY = 124;
        }
        for (int i = 0; i < (int)allies.size(); ++i)
        {
            DrawUnit(hdc, allies[i], allyStatusX, allyStatusY + i * statusPanelGap);
        }
    }

    if (selectedAllyIndex >= 0 &&
        selectedAllyIndex < (int)allies.size() &&
        viewState == BattleViewState::Planning &&
        isAllyHandVisible)
    {
        BattleUnit& selectedAlly = allies[selectedAllyIndex];
        if (cardCacheWarmupIndex < (int)selectedAlly.hand.size())
        {
            RECT unusedRect = { 0, 0, 520, 439 };
            DrawRuntimeBattleCard(
                hdc,
                unusedRect,
                selectedAlly.hand[cardCacheWarmupIndex],
                true,
                0.0f,
                true);
            ++cardCacheWarmupIndex;
        }
        DrawHand(hdc, selectedAlly);
    }
    DrawActOverlay(hdc);
    SetTextColor(hdc, RGB(0, 0, 0));
}

bool BattleScene::IsActiveActionXiaoTaotie() const
{
    return activeActionValid &&
        (activeAction.actorPageRuntime.id == 3019 ||
            ResourceManager::NormalizeBattlePageName(activeAction.actorPageRuntime.name) == L"\xB3C4\xCCA0");
}

bool BattleScene::IsActiveActionXiaoPo() const
{
    return activeActionValid &&
        activeAction.actorPageRuntime.id == 3015 &&
        activeAction.actorDiceCursor == 1;
}

void BattleScene::StartXiaoTaotieCinematic()
{
    cinematic = BattleCinematic();
    cinematic.type = BattleCinematicType::XiaoTaotie;
    cinematic.started = true;
    cinematic.duration = 4.0f;

    const std::wstring firstFrame = GetXiaoTaotieFramePath(0);
    if (resourceManager->GetBitmap(firstFrame) == nullptr)
    {
        cinematic.type = BattleCinematicType::None;
        return;
    }

    const std::wstring frame119 = GetXiaoTaotieFramePath(119);
    cinematic.totalFrames =
        resourceManager->GetBitmap(frame119) != nullptr ? 120 : 45;
    cinematic.playing = true;
    BattleUnit* actor = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    if (actor != nullptr)
    {
        SetUnitMotion(*actor, BattleUnitMotion::BlackSilenceS3);
    }
    if (sceneManager->GetSoundManager() != nullptr)
    {
        sceneManager->GetSoundManager()->Play(L"Asset\\Audio\\Xiao_DragonUp_Start.ogg");
    }
}

void BattleScene::StartXiaoPoCinematic()
{
    cinematic = BattleCinematic();
    cinematic.type = BattleCinematicType::XiaoPo;
    cinematic.started = true;
    cinematic.duration = 1.2f;
    cinematic.totalFrames = 15;

    if (resourceManager->GetBitmap(GetXiaoPoFramePath(0)) == nullptr)
    {
        cinematic.type = BattleCinematicType::None;
        return;
    }
    cinematic.playing = true;
}

void BattleScene::UpdateBattleCinematic(DeltaTime deltaTime)
{
    if (!cinematic.playing)
    {
        return;
    }

    cinematic.elapsed += deltaTime;
    if (cinematic.type == BattleCinematicType::XiaoTaotie &&
        !cinematic.transitionApplied)
    {
        const int damageFrame = cinematic.totalFrames >= 120 ? 80 : 30;
        const float damageTime =
            cinematic.duration * damageFrame / (std::max)(1, cinematic.totalFrames);
        if (cinematic.elapsed >= damageTime)
        {
            cinematic.transitionApplied = true;
            BattleUnit* actor =
                GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
            if (actor != nullptr)
            {
                SetUnitMotion(*actor, BattleUnitMotion::BlackSilenceS5);
            }
            if (sceneManager->GetSoundManager() != nullptr)
            {
                sceneManager->GetSoundManager()->Play(
                    L"Asset\\Audio\\Xiao_DragonUp_End.ogg");
            }
        }
    }
    if (cinematic.elapsed >= cinematic.duration)
    {
        cinematic.elapsed = cinematic.duration;
        cinematic.playing = false;
        if (cinematic.damageApplied)
        {
            hasStartedDiceMotion = true;
            clashTimer = 0.91f;
        }
    }
}

void BattleScene::DrawBattleCinematic(HDC hdc)
{
    if (!cinematic.playing ||
        (cinematic.type != BattleCinematicType::XiaoTaotie &&
            cinematic.type != BattleCinematicType::XiaoPo))
    {
        return;
    }

    const float frameDuration =
        cinematic.totalFrames > 0 ? cinematic.duration / cinematic.totalFrames : cinematic.duration;
    const int frameIndex = (std::min)(
        cinematic.totalFrames - 1,
        frameDuration > 0.0f ? (int)(cinematic.elapsed / frameDuration) : 0);
    const std::wstring framePath =
        cinematic.type == BattleCinematicType::XiaoPo
        ? GetXiaoPoFramePath(frameIndex)
        : GetXiaoTaotieFramePath(frameIndex);

    Gdiplus::Bitmap* bitmap = resourceManager->GetBitmap(framePath);
    if (bitmap == nullptr || bitmap->GetLastStatus() != Gdiplus::Ok)
    {
        cinematic.playing = false;
        cinematic.type = BattleCinematicType::None;
        return;
    }

    Gdiplus::Graphics graphics(hdc);
    graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    graphics.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.DrawImage(
        bitmap,
        Gdiplus::Rect(
            backgroundRect.left,
            backgroundRect.top,
            backgroundRect.right - backgroundRect.left,
            backgroundRect.bottom - backgroundRect.top),
        0,
        0,
        bitmap->GetWidth(),
        bitmap->GetHeight(),
        Gdiplus::UnitPixel);
}
