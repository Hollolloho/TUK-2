#include "BattleScene.h"
#include "AudioManager.h"
#include "SceneManager.h"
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
BattleScene::BattleScene(SceneManager* manager, ResourceManager* resource)
    : sceneManager(manager), resourceManager(resource)
{
}

void BattleScene::Enter(const RECT& rt)
{
    backgroundRect = rt;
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
    SetupStage();
    UpdateBattleBgm();
}

void BattleScene::Finish()
{
    AudioManager::Instance().StopBgm();
    Renderer::ClearCachedResources();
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
    AudioManager::Instance().Update();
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
    DrawBattleEffects(hdc);

    EndBattleCamera(hdc, cameraApplied);

    DrawBattleCinematic(hdc);
    DrawClashOverlay(hdc);
    DrawTopBattleFrame(hdc);
    if (viewState == BattleViewState::Planning)
    {
        DrawClashButton(hdc);
        if (isDebugOverlayVisible)
        {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(215, 195, 150));
        RECT stageSelectRect =
        {
            backgroundRect.left + 32,
            backgroundRect.top + 92,
            backgroundRect.left + 620,
            backgroundRect.top + 126
        };
        DrawText(hdc, L"임시 스테이지 선택: 1 쥐 / 2 검지 수행자 / 3 샤오+미리스 / 4 샤오 E.G.O", -1,
            &stageSelectRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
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
    DrawDebugOverlay(hdc);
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
        (activeAction.actorPageRuntime.id == 3011 ||
            activeAction.actorPageRuntime.id == 3015);
}

void BattleScene::StartXiaoTaotieCinematic()
{
    cinematic = BattleCinematic();
    cinematic.type = BattleCinematicType::XiaoTaotie;
    cinematic.started = true;
    cinematic.duration = 4.0f;

    const std::wstring firstFrame = GetXiaoTaotieFramePath(0);
    if (Renderer::GetSourceBitmap(firstFrame) == nullptr)
    {
        cinematic.type = BattleCinematicType::None;
        return;
    }

    const std::wstring frame119 = GetXiaoTaotieFramePath(119);
    cinematic.totalFrames =
        Renderer::GetSourceBitmap(frame119) != nullptr ? 120 : 45;
    cinematic.playing = true;
}

void BattleScene::StartXiaoPoCinematic()
{
    cinematic = BattleCinematic();
    cinematic.type = BattleCinematicType::XiaoPo;
    cinematic.started = true;
    cinematic.duration = 1.2f;
    cinematic.totalFrames = 15;

    if (Renderer::GetSourceBitmap(GetXiaoPoFramePath(0)) == nullptr)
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

    Gdiplus::Bitmap* bitmap = Renderer::GetSourceBitmap(framePath);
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
