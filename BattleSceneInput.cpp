#include "BattleScene.h"
#include "SceneManager.h"
#include "GameDataManager.h"
#include "SkillData.h"

#include <algorithm>

void BattleScene::OnMouseDown(int x, int y)
{
    if (cinematic.playing)
    {
        return;
    }
    if (actOverlayType == ActOverlayType::Victory || actOverlayType == ActOverlayType::Defeat)
    {
        AdvanceBattle();
        return;
    }

    if (isActOverlayBlocking)
    {
        return;
    }

    if (viewState != BattleViewState::Planning)
    {
        return;
    }

    if (IsPointInRect(x, y, clashButtonRect))
    {
        StartClashAnimation();
        return;
    }

    int allySlotIndex = 0;
    int allyIndex = HitTestAllySpeedDiceSlot(x, y, &allySlotIndex);
    if (allyIndex >= 0 && allyIndex < (int)allies.size())
    {
        if (selectedAllyIndex != allyIndex)
        {
            selectedCardIndex = -1;
            hoveredCardIndex = -1;
            isTargeting = false;
            isTargetLocked = false;
            selectedTargetEnemyIndex = -1;
            cardCacheWarmupIndex = 0;
        }
        selectedAllyIndex = allyIndex;
        selectedAllySlotIndex = allySlotIndex;
        isAllySlotExplicitlySelected = true;
        isAllyHandVisible = true;
        QueueBattleSound(BattleSoundCue::DiceClick);
        if (TryShowSpeedDicePagePopup(x, y, true))
        {
            return;
        }
        HideSpeedDicePagePopup();
        battleLog = L"Speed dice selected.";
        return;
    }

    if (isAllyHandVisible && TrySelectCard(x, y))
    {
        HideSpeedDicePagePopup();
        return;
    }

    if (isTargeting)
    {
        if (isTargetLocked)
        {
            if (!TryShowSpeedDicePagePopup(x, y, true))
            {
                HideSpeedDicePagePopup();
                isAllyHandVisible = false;
            }
            return;
        }

        if (TrySelectTargetDice(x, y))
        {
            HideSpeedDicePagePopup();
            if (battleLog.empty() || battleLog == L"Select enemy speed dice.")
            {
                battleLog = L"Target selected.";
            }
        }
        return;
    }

    if (TryShowSpeedDicePagePopup(x, y, true))
    {
        if (!visibleSpeedPageIsAlly)
        {
            isAllyHandVisible = false;
        }
        return;
    }

    HideSpeedDicePagePopup();
    isAllyHandVisible = false;
}

void BattleScene::OnMouseUp(int x, int y)
{
    if (cinematic.playing)
    {
        return;
    }
    if (phase == BattlePhase::Victory || phase == BattlePhase::Defeat)
    {
        return;
    }
    (void)x;
    (void)y;
}

void BattleScene::OnRightMouseDown(int x, int y)
{
    if (cinematic.playing)
    {
        return;
    }
    if (phase == BattlePhase::Victory || phase == BattlePhase::Defeat)
    {
        return;
    }
    const bool cancelingPendingCard =
        isTargeting && !isTargetLocked && selectedCardIndex >= 0;
    int allySlotIndex = 0;
    int allyIndex = HitTestAllySpeedDiceSlot(x, y, &allySlotIndex);
    if (cancelingPendingCard && allyIndex < 0)
    {
        allyIndex = selectedAllyIndex >= 0 && selectedAllyIndex < (int)allies.size()
            ? selectedAllyIndex
            : -1;
        allySlotIndex = selectedAllySlotIndex;
    }
    if (allyIndex < 0 || allyIndex >= (int)allies.size())
    {
        return;
    }

    isTargeting = false;
    isTargetLocked = false;
    isClashButtonHovered = false;
    selectedCardIndex = -1;
    selectedAllyIndex = allyIndex;
    selectedAllySlotIndex = allySlotIndex;
    isAllySlotExplicitlySelected = true;
    selectedTargetEnemyIndex = -1;
    if (!cancelingPendingCard)
    {
        allies[allyIndex].CancelAssignedPage(allySlotIndex, true);
    }
    isAllyHandVisible = true;
    HideSpeedDicePagePopup();
    QueueBattleSound(BattleSoundCue::CardCancel);
    battleLog = L"Target canceled.";
}

void BattleScene::OnMouseMove(int x, int y)
{
    if (cinematic.playing)
    {
        return;
    }
    if (phase == BattlePhase::Victory || phase == BattlePhase::Defeat)
    {
        return;
    }
    isClashButtonHovered = viewState == BattleViewState::Planning && IsPointInRect(x, y, clashButtonRect);
    const int previousHoveredCardIndex = hoveredCardIndex;
    hoveredCardIndex =
        viewState == BattleViewState::Planning &&
        selectedAllyIndex >= 0 &&
        selectedAllyIndex < (int)allies.size()
        ? (isAllyHandVisible ? HitTestHandCard(allies[selectedAllyIndex], x, y) : -1)
        : -1;
    if (hoveredCardIndex >= 0 && hoveredCardIndex != previousHoveredCardIndex)
    {
        QueueBattleSound(BattleSoundCue::CardOver);
    }
    int hoveredAllySlotIndex = -1;
    int hoveredAllyIndex = viewState == BattleViewState::Planning
        ? HitTestAllySpeedDiceSlot(x, y, &hoveredAllySlotIndex)
        : -1;
    this->hoveredAllyUnitIndex = hoveredAllyIndex;
    this->hoveredAllySlotIndex = hoveredAllySlotIndex;
    isSelectedAllySpeedDiceHovered =
        hoveredAllyIndex == selectedAllyIndex &&
        hoveredAllySlotIndex == selectedAllySlotIndex;

    if (viewState == BattleViewState::Planning && !isSpeedPagePopupPinned)
    {
        if (!TryShowSpeedDicePagePopup(x, y, false))
        {
            HideSpeedDicePagePopup();
        }
    }

    if (isTargeting && !isTargetLocked)
    {
        int targetSlotIndex = 0;
        int targetIndex = HitTestEnemySpeedDiceSlot(x, y, &targetSlotIndex);
        if (targetIndex >= 0)
        {
            arrowEnd = GetSpeedDiceCenter(enemies[targetIndex], targetSlotIndex);
        }
        else
        {
            arrowEnd = { x, y };
        }
    }
}

void BattleScene::OnKeyDown(WPARAM key)
{
    if (key == VK_ESCAPE)
    {
        PostQuitMessage(0);
        return;
    }

    if (key >= VK_F1 && key <= VK_F3)
    {
        stagePreset = static_cast<BattleStagePreset>(
            static_cast<int>(BattleStagePreset::Rats) + (int)(key - VK_F1));
        SetupStage();
        return;
    }

    if (key == VK_F4)
    {
        stagePreset = BattleStagePreset::XiaoEgo;
        xiaoPhase = XiaoBattlePhase::Phase1_XiaoAndMiris;
        SetupStage();
        StartXiaoPhase2Transition();
        return;
    }

    if (key == VK_F5)
    {
        BattleUnit* blackSilence = nullptr;
        for (BattleUnit& ally : allies)
        {
            if (!ally.IsDead() && ally.character.corePage.id == 2001)
            {
                blackSilence = &ally;
                break;
            }
        }
        if (blackSilence == nullptr)
        {
            battleLog = L"Cheat: Black Silence ally not found.";
            return;
        }

        const bool alreadyAvailable =
            std::any_of(
                blackSilence->hand.begin(),
                blackSilence->hand.end(),
                [](const BattlePage& page) { return page.id == 2010; }) ||
            std::any_of(
                blackSilence->speedDiceSlots.begin(),
                blackSilence->speedDiceSlots.end(),
                [](const SpeedDiceSlot& slot)
                {
                    return slot.hasPage && slot.equippedPage.id == 2010;
                });
        if (!alreadyAvailable)
        {
            SkillData* furioso =
                sceneManager->GetGameDataManager()->GetSkill(2010);
            if (furioso != nullptr)
            {
                blackSilence->hand.push_back(
                    sceneManager->GetGameDataManager()->CreateBattlePage(*furioso));
            }
        }
        battleLog = L"Cheat: Furioso is available.";
        return;
    }

    if (key == VK_F6)
    {
        StartXiaoTaotieCinematic();
        return;
    }

    if (key == VK_F7)
    {
        cheatModeEnabled = !cheatModeEnabled;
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
        battleLog = cheatModeEnabled
            ? L"Cheat mode ON: infinite light and ally invincibility."
            : L"Cheat mode OFF.";
        return;
    }

    if (key == VK_F8)
    {
        if ((stagePreset == BattleStagePreset::XiaoAndMiris || stagePreset == BattleStagePreset::XiaoEgo) &&
            xiaoPhase != XiaoBattlePhase::Phase2_XiaoEgo)
        {
            StartXiaoPhase2Transition();
            battleLog = L"Cheat: advanced to Xiao E.G.O phase.";
            return;
        }

        phase = BattlePhase::Victory;
        viewState = BattleViewState::Planning;
        isClashAnimating = false;
        isReturningToHome = false;
        activeActionValid = false;
        actionQueue.clear();
        actOverlayType = ActOverlayType::Victory;
        actOverlayTimer = 0.0f;
        isActOverlayBlocking = true;
        HideSpeedDicePagePopup();
        battleLog = L"Cheat: instant victory.";
        QueueBattleSound(BattleSoundCue::Victory);
        return;
    }

    if (key == 'P')
    {
        if (viewState == BattleViewState::Planning && !isClashAnimating)
        {
            AutoAssignPlayerCards();
        }
    }

    if (key == 'V')
    {
        phase = BattlePhase::Victory;
        viewState = BattleViewState::Planning;
        isClashAnimating = false;
        isReturningToHome = false;
        activeActionValid = false;
        actionQueue.clear();
        actOverlayType = ActOverlayType::Victory;
        actOverlayTimer = 0.0f;
        isActOverlayBlocking = true;
        HideSpeedDicePagePopup();
        battleLog = L"Presentation victory.";
        QueueBattleSound(BattleSoundCue::Victory);
    }
}

int BattleScene::HitTestHandCard(const BattleUnit& unit, int x, int y) const
{
    for (int i = (int)unit.hand.size() - 1; i >= 0; --i)
    {
        RECT cardRect = GetHandCardRect(unit, i);
        if (IsPointInRect(x, y, cardRect))
        {
            return i;
        }
    }
    return -1;
}

RECT BattleScene::GetHandCardRect(const BattleUnit& unit, int cardIndex) const
{
    constexpr int cardWidth = 150;
    constexpr int cardHeight = 199;
    constexpr int defaultCardGap = -22;
    constexpr int maxHandWidth = 880;
    constexpr int handHoverPushX = 190;

    int cardGap = defaultCardGap;
    if ((int)unit.hand.size() > 1)
    {
        int neededWidth = (int)unit.hand.size() * cardWidth +
            ((int)unit.hand.size() - 1) * cardGap;
        if (neededWidth > maxHandWidth)
        {
            cardGap =
                (maxHandWidth - (int)unit.hand.size() * cardWidth) /
                ((int)unit.hand.size() - 1);
        }
    }

    int totalWidth = (int)unit.hand.size() * cardWidth +
        ((int)unit.hand.size() - 1) * cardGap;
    int cardX = (backgroundRect.right - totalWidth) / 2 +
        cardIndex * (cardWidth + cardGap);
    if (hoveredCardIndex >= 0 && cardIndex > hoveredCardIndex)
    {
        cardX += handHoverPushX;
    }
    int cardY = backgroundRect.bottom - cardHeight - 18 +
        (cardIndex % 2 == 1 ? 10 : 0);
    return { cardX, cardY, cardX + cardWidth, cardY + cardHeight };
}

bool BattleScene::TrySelectCard(int x, int y)
{
    if (allies.empty())
    {
        return false;
    }

    if (selectedAllyIndex < 0 || selectedAllyIndex >= (int)allies.size())
    {
        return false;
    }
    BattleUnit& unit = allies[selectedAllyIndex];
    if (unit.IsDead() || unit.IsStaggered())
    {
        battleLog = L"Cannot act while staggered.";
        return false;
    }
    for (int i = (int)unit.hand.size() - 1; i >= 0; --i)
    {
        RECT cardRect = GetHandCardRect(unit, i);
        if (IsPointInRect(x, y, cardRect))
        {
            if (!cheatModeEnabled && unit.light < unit.hand[i].cost)
            {
                battleLog = L"Not enough light.";
                return true;
            }

            selectedCardIndex = i;
            hoveredCardIndex = -1;
            int targetSlotIndex = selectedAllySlotIndex;
            if (!isAllySlotExplicitlySelected ||
                targetSlotIndex < 0 || targetSlotIndex >= (int)unit.speedDiceSlots.size())
            {
                targetSlotIndex = 0;
                for (int slotIndex = 0; slotIndex < (int)unit.speedDiceSlots.size(); ++slotIndex)
                {
                    if (!unit.speedDiceSlots[slotIndex].hasPage)
                    {
                        targetSlotIndex = slotIndex;
                        break;
                    }
                }
            }
            selectedAllySlotIndex = targetSlotIndex;
            isAllySlotExplicitlySelected = true;
            selectedTargetEnemyIndex = -1;
            isTargeting = true;
            isTargetLocked = false;
            arrowStart = GetPlayerSpeedDiceCenter();

            BattleUnit* target = GetFirstLivingUnit(enemies);
            if (target != nullptr)
            {
                arrowEnd = GetSpeedDiceCenter(*target);
            }
            else
            {
                arrowEnd = { x, y };
            }

            QueueBattleSound(BattleSoundCue::CardSelect);
            battleLog = L"Select target.";
            return true;
        }
    }

    return false;
}

bool BattleScene::TrySelectTargetDice(int x, int y)
{
    if (allies.empty() ||
        selectedAllyIndex < 0 ||
        selectedAllyIndex >= (int)allies.size() ||
        selectedCardIndex < 0 ||
        selectedCardIndex >= (int)allies[selectedAllyIndex].hand.size())
    {
        battleLog = L"Select a card first.";
        return false;
    }

    int targetSlotIndex = 0;
    selectedTargetEnemyIndex = HitTestEnemySpeedDiceSlot(x, y, &targetSlotIndex);
    if (selectedTargetEnemyIndex < 0)
    {
        battleLog = L"Select enemy speed dice.";
        return false;
    }

    BattleUnit& unit = allies[selectedAllyIndex];
    BattlePage selectedPage = unit.hand[selectedCardIndex];
    const int selectedHandIndex = selectedCardIndex;
    unit.CancelAssignedPage(selectedAllySlotIndex, true);

    SpeedDiceSlot* slot = GetSpeedDiceSlot(unit, selectedAllySlotIndex);
    if (slot != nullptr)
    {
        slot->handPageIndex = -1;
        slot->equippedPage = selectedPage;
        slot->battlePageId = selectedPage.id;
        slot->targetUnitIndex = selectedTargetEnemyIndex;
        slot->targetDiceIndex = targetSlotIndex;
        slot->hasPage = true;
        slot->hasTarget = true;
        slot->resolved = false;
        unit.hand.erase(unit.hand.begin() + selectedHandIndex);
        selectedCardIndex = -1;
        hoveredCardIndex = -1;
        QueueBattleSound(BattleSoundCue::CardApply);
    }

    SpeedDiceSlot* targetSlotMutable = GetSpeedDiceSlot(enemies[selectedTargetEnemyIndex], targetSlotIndex);
    if (slot != nullptr && targetSlotMutable != nullptr && targetSlotMutable->hasPage)
    {
        bool alreadyClashing =
            targetSlotMutable->hasTarget &&
            targetSlotMutable->targetUnitIndex == selectedAllyIndex &&
            targetSlotMutable->targetDiceIndex == selectedAllySlotIndex;
        if (!alreadyClashing && slot->speedValue > targetSlotMutable->speedValue)
        {
            targetSlotMutable->targetUnitIndex = selectedAllyIndex;
            targetSlotMutable->targetDiceIndex = selectedAllySlotIndex;
            targetSlotMutable->hasTarget = true;
            battleLog = L"Clash intercepted.";
        }
    }

    arrowEnd = GetSpeedDiceCenter(enemies[selectedTargetEnemyIndex], targetSlotIndex);
    isTargetLocked = true;
    const SpeedDiceSlot* targetSlot = GetSpeedDiceSlot(enemies[selectedTargetEnemyIndex], targetSlotIndex);
    if (targetSlot == nullptr || !targetSlot->hasPage)
    {
        battleLog = L"One-sided target selected.";
    }
    return true;
}

int BattleScene::HitTestEnemySpeedDice(int x, int y) const
{
    return HitTestEnemySpeedDiceSlot(x, y, nullptr);
}

int BattleScene::HitTestAllySpeedDiceSlot(int x, int y, int* outSlotIndex) const
{
    int bestUnitIndex = -1;
    int bestSlotIndex = -1;
    int bestDistanceSquared = INT_MAX;
    for (int i = 0; i < (int)allies.size(); ++i)
    {
        const BattleUnit& ally = allies[i];
        if (ally.IsDead())
        {
            continue;
        }

        for (int slotIndex = 0; slotIndex < (int)ally.speedDiceSlots.size(); ++slotIndex)
        {
            if (ally.speedDiceSlots[slotIndex].speedValue <= 0)
            {
                continue;
            }

            const SpeedDiceLayout layout = GetSpeedDiceLayout(ally, slotIndex);
            const RECT hitRect = layout.hitRect;
            int centerX = layout.center.x;
            int centerY = layout.center.y;
            int dx = x - centerX;
            int dy = y - centerY;
            if (IsPointInRect(x, y, hitRect))
            {
                int distanceSquared = dx * dx + dy * dy;
                if (distanceSquared < bestDistanceSquared)
                {
                    bestDistanceSquared = distanceSquared;
                    bestUnitIndex = i;
                    bestSlotIndex = slotIndex;
                }
            }
        }
    }

    if (bestUnitIndex >= 0 && outSlotIndex != nullptr)
    {
        *outSlotIndex = bestSlotIndex;
    }
    return bestUnitIndex;
}

int BattleScene::HitTestEnemySpeedDiceSlot(int x, int y, int* outSlotIndex) const
{
    int bestUnitIndex = -1;
    int bestSlotIndex = -1;
    int bestDistanceSquared = INT_MAX;
    for (int i = 0; i < (int)enemies.size(); ++i)
    {
        const BattleUnit& enemy = enemies[i];
        if (enemy.IsDead() || IsXiaoPhase1Disabled(enemy))
        {
            continue;
        }

        for (int slotIndex = 0; slotIndex < (int)enemy.speedDiceSlots.size(); ++slotIndex)
        {
            if (enemy.speedDiceSlots[slotIndex].speedValue <= 0)
            {
                continue;
            }

            const SpeedDiceLayout layout = GetSpeedDiceLayout(enemy, slotIndex);
            const RECT hitRect = layout.hitRect;
            int centerX = layout.center.x;
            int centerY = layout.center.y;
            int dx = x - centerX;
            int dy = y - centerY;
            if (IsPointInRect(x, y, hitRect))
            {
                int distanceSquared = dx * dx + dy * dy;
                if (distanceSquared < bestDistanceSquared)
                {
                    bestDistanceSquared = distanceSquared;
                    bestUnitIndex = i;
                    bestSlotIndex = slotIndex;
                }
            }
        }
    }

    if (bestUnitIndex >= 0 && outSlotIndex != nullptr)
    {
        *outSlotIndex = bestSlotIndex;
    }
    return bestUnitIndex;
}

bool BattleScene::IsPointInRect(int x, int y, const RECT& rect) const
{
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
}

bool BattleScene::TryShowEnemyIntent(int x, int y)
{
    return TryShowSpeedDicePagePopup(x, y, false);
}

bool BattleScene::TryShowSpeedDicePagePopup(int x, int y, bool pinned)
{
    int slotIndex = 0;
    int allyIndex = HitTestAllySpeedDiceSlot(x, y, &slotIndex);
    if (allyIndex >= 0 && allyIndex < (int)allies.size())
    {
        const BattleUnit& ally = allies[allyIndex];
        const SpeedDiceSlot* slot = GetSpeedDiceSlot(ally, slotIndex);
        if (ally.IsStaggered() || slot == nullptr || !slot->hasPage || slot->equippedPage.id <= 0)
        {
            return false;
        }

        isSpeedPagePopupVisible = true;
        isSpeedPagePopupPinned = pinned;
        visibleSpeedPageIsAlly = true;
        visibleSpeedPageUnitIndex = allyIndex;
        visibleSpeedPageSlotIndex = slotIndex;
        isEnemyIntentVisible = false;
        visibleEnemyIntentIndex = -1;
        visibleEnemyIntentSlotIndex = 0;
        battleLog = ally.character.name + L" - " + slot->equippedPage.name;
        return true;
    }

    int enemyIndex = HitTestEnemySpeedDiceSlot(x, y, &slotIndex);
    if (enemyIndex >= 0 && enemyIndex < (int)enemies.size())
    {
        const BattleUnit& enemy = enemies[enemyIndex];
        const SpeedDiceSlot* slot = GetSpeedDiceSlot(enemy, slotIndex);
        if (enemy.IsStaggered() || slot == nullptr || !slot->hasPage)
        {
            return false;
        }
        const BattlePage* page = slot->equippedPage.id > 0 ? &slot->equippedPage : nullptr;
        if (page == nullptr)
        {
            if (slot->handPageIndex < 0 || slot->handPageIndex >= (int)enemy.hand.size())
            {
                return false;
            }
            page = &enemy.hand[slot->handPageIndex];
        }

        isSpeedPagePopupVisible = true;
        isSpeedPagePopupPinned = pinned;
        visibleSpeedPageIsAlly = false;
        visibleSpeedPageUnitIndex = enemyIndex;
        visibleSpeedPageSlotIndex = slotIndex;

        isEnemyIntentVisible = true;
        visibleEnemyIntentIndex = enemyIndex;
        visibleEnemyIntentSlotIndex = slotIndex;
        enemyIntentArrowStart = GetSpeedDiceCenter(enemy, slotIndex);
        if (slot->hasTarget && slot->targetUnitIndex >= 0 && slot->targetUnitIndex < (int)allies.size())
        {
            enemyIntentArrowEnd = GetSpeedDiceCenter(allies[slot->targetUnitIndex], slot->targetDiceIndex);
            battleLog = enemy.character.name + L" targets " + allies[slot->targetUnitIndex].character.name +
                L" with " + page->name;
        }
        else
        {
            enemyIntentArrowEnd = enemyIntentArrowStart;
            battleLog = enemy.character.name + L" uses " + page->name;
        }
        return true;
    }

    return false;
}

void BattleScene::HideSpeedDicePagePopup()
{
    isSpeedPagePopupVisible = false;
    isSpeedPagePopupPinned = false;
    visibleSpeedPageIsAlly = false;
    visibleSpeedPageUnitIndex = -1;
    visibleSpeedPageSlotIndex = 0;
    isEnemyIntentVisible = false;
    visibleEnemyIntentIndex = -1;
    visibleEnemyIntentSlotIndex = 0;
}
