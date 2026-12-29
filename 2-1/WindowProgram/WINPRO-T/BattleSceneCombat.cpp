#include "BattleScene.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "GameDataManager.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <sstream>

namespace
{

    const wchar_t* GetResistanceDisplayText(ResistanceLevel resistance)
    {
        switch (resistance)
        {
        case ResistanceLevel::Fatal: return L"취약";
        case ResistanceLevel::Weak: return L"약점";
        case ResistanceLevel::Normal: return L"보통";
        case ResistanceLevel::Endure: return L"견딤";
        case ResistanceLevel::Ineffective: return L"내성";
        default: return L"";
        }
    }
}

void BattleScene::LogCombatEvent(
    const wchar_t* eventName,
    const BattleUnit* unit,
    int slotIndex,
    const BattlePage* page,
    int actorRoll,
    int targetRoll,
    bool massDestroyed) const
{
    std::wstringstream stream;
    stream << L"[Battle] turn=" << turn
        << L" phase=" << static_cast<int>(phase)
        << L" event=" << (eventName != nullptr ? eventName : L"");
    if (unit != nullptr) stream << L" unit=" << unit->character.name;
    if (slotIndex >= 0) stream << L" slot=" << slotIndex;
    if (page != nullptr) stream << L" page=" << page->name;
    if (actorRoll >= 0) stream << L" actorRoll=" << actorRoll;
    if (targetRoll >= 0) stream << L" targetRoll=" << targetRoll;
    stream << L" massDestroyed=" << (massDestroyed ? 1 : 0) << L"\n";
    OutputDebugStringW(stream.str().c_str());
}

void BattleScene::AdvanceBattle()
{
    if (phase == BattlePhase::Victory || phase == BattlePhase::Defeat)
    {
        sceneManager->ChangeScene(SceneType::Lobby);
        return;
    }

    switch (phase)
    {
    case BattlePhase::StageStart:
        phase = BattlePhase::TurnStart;
        battleLog = L"Turn start.";
        break;
    case BattlePhase::TurnStart:
        ++turn;
        phase = BattlePhase::DiceRoll;
        RollSpeedDice();
        battleLog = L"Speed dice rolled.";
        break;
    case BattlePhase::DiceRoll:
        phase = BattlePhase::Clash;
        RunClash();
        break;
    case BattlePhase::Clash:
        phase = BattlePhase::TurnEnd;
        battleLog = L"Turn end.";
        break;
    case BattlePhase::TurnEnd:
        if (!HasLivingUnit(enemies))
        {
            phase = BattlePhase::Victory;
            battleLog = L"Victory. Click to result.";
        }
        else if (!HasLivingUnit(allies))
        {
            phase = BattlePhase::Defeat;
            battleLog = L"Defeat. Click to result.";
        }
        else
        {
            phase = BattlePhase::TurnStart;
            battleLog = L"Next turn.";
        }
        break;
    default:
        phase = BattlePhase::TurnStart;
        break;
    }
}

void BattleScene::BuildActionQueue()
{
    actionQueue.clear();

    for (int allyIndex = 0; allyIndex < (int)allies.size(); ++allyIndex)
    {
        BattleUnit& ally = allies[allyIndex];
        if (ally.IsDead() || ally.IsStaggered())
        {
            continue;
        }

        for (int allySlotIndex = 0; allySlotIndex < (int)ally.speedDiceSlots.size(); ++allySlotIndex)
        {
            SpeedDiceSlot& allySlot = ally.speedDiceSlots[allySlotIndex];
            if (!allySlot.hasPage || !allySlot.hasTarget ||
                allySlot.equippedPage.id <= 0 ||
                allySlot.targetUnitIndex < 0 || allySlot.targetUnitIndex >= (int)enemies.size())
            {
                continue;
            }

            BattleUnit& targetEnemy = enemies[allySlot.targetUnitIndex];
            if (targetEnemy.IsDead() || IsXiaoPhase1Disabled(targetEnemy))
            {
                continue;
            }

            SpeedDiceSlot* targetSlot = GetSpeedDiceSlot(targetEnemy, allySlot.targetDiceIndex);
            BattleAction action;
            action.actorIsAlly = true;
            action.actorIndex = allyIndex;
            action.targetIndex = allySlot.targetUnitIndex;
            action.actorSlotIndex = allySlotIndex;
            action.targetSlotIndex = allySlot.targetDiceIndex;
            action.actorPageIndex = allySlot.handPageIndex;
            action.targetPageIndex = targetSlot != nullptr ? targetSlot->handPageIndex : targetEnemy.equippedPageIndex;
            action.isClash = !targetEnemy.IsStaggered() &&
                !allySlot.equippedPage.IsAreaAttack() &&
                targetSlot != nullptr && targetSlot->hasPage &&
                targetSlot->equippedPage.id > 0 &&
                !targetSlot->equippedPage.IsAreaAttack() &&
                !targetSlot->equippedPage.WithoutCounterDice().dices.empty() &&
                targetSlot->hasTarget &&
                targetSlot->targetUnitIndex == allyIndex && targetSlot->targetDiceIndex == allySlotIndex;
            action.actorPageRuntime =
                BuildRuntimePageForAction(allySlot.equippedPage, ally);
            action.actorPageRuntime.equipped = true;
            action.targetPageRuntime = targetSlot != nullptr && targetSlot->equippedPage.id > 0
                ? BuildRuntimePageForAction(targetSlot->equippedPage, targetEnemy)
                : CreateRuntimePage(targetEnemy, action.targetPageIndex);
            action.targetPageRuntime.equipped = action.targetPageRuntime.id > 0;
            actionQueue.push_back(action);
        }
    }

    for (int i = 0; i < (int)enemies.size(); ++i)
    {
        BattleUnit& enemy = enemies[i];
        if (enemy.IsDead() || enemy.IsStaggered() || IsXiaoPhase1Disabled(enemy))
        {
            continue;
        }

        for (int enemySlotIndex = 0; enemySlotIndex < (int)enemy.speedDiceSlots.size(); ++enemySlotIndex)
        {
            SpeedDiceSlot& enemySlot = enemy.speedDiceSlots[enemySlotIndex];
            if (!enemySlot.hasPage || !enemySlot.hasTarget ||
                enemySlot.equippedPage.id <= 0 ||
                enemySlot.targetUnitIndex < 0 || enemySlot.targetUnitIndex >= (int)allies.size())
            {
                continue;
            }

            bool clashedByAlly = false;
            if (enemySlot.targetUnitIndex >= 0 && enemySlot.targetUnitIndex < (int)allies.size())
            {
                const BattleUnit& targetAlly = allies[enemySlot.targetUnitIndex];
                const SpeedDiceSlot* allySlot = GetSpeedDiceSlot(targetAlly, enemySlot.targetDiceIndex);
                clashedByAlly = !enemySlot.equippedPage.IsAreaAttack() &&
                    allySlot != nullptr && allySlot->hasPage &&
                    !allySlot->equippedPage.IsAreaAttack() && allySlot->hasTarget &&
                    allySlot->targetUnitIndex == i && allySlot->targetDiceIndex == enemySlotIndex;
            }
            if (clashedByAlly)
            {
                continue;
            }

            BattleAction action;
            action.actorIsAlly = false;
            action.actorIndex = i;
            action.targetIndex = enemySlot.targetUnitIndex;
            action.actorSlotIndex = enemySlotIndex;
            action.targetSlotIndex = enemySlot.targetDiceIndex;
            action.actorPageIndex = enemySlot.handPageIndex;
            action.targetPageIndex = -1;
            action.isClash = false;
            action.actorPageRuntime = enemySlot.equippedPage.id > 0
                ? BuildRuntimePageForAction(enemySlot.equippedPage, enemy)
                : CreateRuntimePage(enemy, action.actorPageIndex);
            action.actorPageRuntime.equipped = true;
            actionQueue.push_back(action);
        }
    }

    std::stable_sort(actionQueue.begin(), actionQueue.end(), [&](const BattleAction& a, const BattleAction& b)
        {
            const BattleUnit* aUnit = GetActionUnit(a.actorIsAlly, a.actorIndex);
            const BattleUnit* bUnit = GetActionUnit(b.actorIsAlly, b.actorIndex);
            const SpeedDiceSlot* aSlot = aUnit != nullptr ? GetSpeedDiceSlot(*aUnit, a.actorSlotIndex) : nullptr;
            const SpeedDiceSlot* bSlot = bUnit != nullptr ? GetSpeedDiceSlot(*bUnit, b.actorSlotIndex) : nullptr;
            auto actionPriority = [](const BattlePage& page)
            {
                if (page.IsAreaAttack())
                {
                    return 0;
                }
                if (page.IsRanged())
                {
                    return 1;
                }
                return 2;
            };
            int aPriority = actionPriority(a.actorPageRuntime);
            int bPriority = actionPriority(b.actorPageRuntime);
            if (aPriority != bPriority)
            {
                return aPriority < bPriority;
            }
            if (aPriority == 0)
            {
                if (a.actorIsAlly != b.actorIsAlly)
                {
                    return a.actorIsAlly;
                }
                if (a.actorIndex == b.actorIndex)
                {
                    return a.actorSlotIndex < b.actorSlotIndex;
                }
                return false;
            }
            int aSpeed = aSlot != nullptr ? aSlot->speedValue : 0;
            int bSpeed = bSlot != nullptr ? bSlot->speedValue : 0;
            if (aSpeed != bSpeed)
            {
                return aSpeed > bSpeed;
            }
            if (a.actorIsAlly == b.actorIsAlly && a.actorIndex == b.actorIndex)
            {
                return a.actorSlotIndex < b.actorSlotIndex;
            }
            return false;
        });
}

BattlePage BattleScene::CreateRuntimePage(const BattleUnit& unit, int handPageIndex) const
{
    if (handPageIndex < 0 || handPageIndex >= (int)unit.hand.size())
    {
        return BattlePage();
    }

    return BuildRuntimePageForAction(unit.hand[handPageIndex], unit);
}

BattlePage BattleScene::BuildRuntimePageForAction(
    const BattlePage& basePage,
    const BattleUnit& owner) const
{
    BattlePage runtime = basePage;
    int attackPowerBonus = 0;
    int defencePowerBonus = 0;
    const bool powerNullified =
        stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo &&
        xiaoPhaseTurn % 2 == 1;
    auto collectPower = [&](const std::vector<StatusEffect>& statuses)
    {
        for (const StatusEffect& status : statuses)
        {
            if (powerNullified)
            {
                continue;
            }
            if (status.type == StatusEffectType::Strength)
            {
                attackPowerBonus += status.stack;
            }
            else if (status.type == StatusEffectType::Feeble)
            {
                attackPowerBonus -= status.stack;
            }
            else if (status.type == StatusEffectType::Endurance)
            {
                defencePowerBonus += status.stack;
            }
        }
    };
    collectPower(owner.statuses);
    collectPower(owner.currentBuffs);

    for (BattleDice& dice : runtime.dices)
    {
        if (dice.skillType == SkillType::Attack || dice.skillType == SkillType::Ranged)
        {
            dice.minValue += attackPowerBonus;
            dice.maxValue += attackPowerBonus;
            if (dice.minValue < 0)
            {
                dice.minValue = 0;
            }
            if (dice.maxValue < dice.minValue)
            {
                dice.maxValue = dice.minValue;
            }
        }
        else if (dice.IsDefence())
        {
            dice.minValue += defencePowerBonus;
            dice.maxValue += defencePowerBonus;
        }
    }

    std::wstring runtimeLog =
        L"[RuntimePage] owner=" + owner.character.name +
        L" page=" + runtime.name +
        L" powerNull=" + std::to_wstring(powerNullified ? 1 : 0) +
        L" attackPower=" + std::to_wstring(attackPowerBonus) +
        L" defencePower=" + std::to_wstring(defencePowerBonus) + L"\n";
    OutputDebugStringW(runtimeLog.c_str());
    return runtime;
}

BattleUnit* BattleScene::GetActionUnit(bool isAlly, int index)
{
    std::vector<BattleUnit>& units = isAlly ? allies : enemies;
    if (index < 0 || index >= (int)units.size())
    {
        return nullptr;
    }

    return &units[index];
}

BattlePage* BattleScene::GetEquippedPage(BattleUnit& unit, int slotIndex)
{
    SpeedDiceSlot* slot = GetSpeedDiceSlot(unit, slotIndex);
    int handPageIndex = slot != nullptr ? slot->handPageIndex : unit.equippedPageIndex;
    if (handPageIndex < 0 || handPageIndex >= (int)unit.hand.size())
    {
        return nullptr;
    }

    return &unit.hand[handPageIndex];
}

const SpeedDiceSlot* BattleScene::GetSpeedDiceSlot(const BattleUnit& unit, int slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= (int)unit.speedDiceSlots.size())
    {
        return nullptr;
    }

    return &unit.speedDiceSlots[slotIndex];
}

SpeedDiceSlot* BattleScene::GetSpeedDiceSlot(BattleUnit& unit, int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= (int)unit.speedDiceSlots.size())
    {
        return nullptr;
    }

    return &unit.speedDiceSlots[slotIndex];
}

void BattleScene::StartNextAction()
{
    activeActionValid = false;
    hasResolvedActionDice = false;
    hasStartedDiceMotion = false;
    hasArrivedForActiveAction = false;
    consumeActorDice = true;
    consumeTargetDice = true;
    currentDiceIndex = 0;
    hasArrivedForActiveAction = false;

    if (actionQueue.empty())
    {
        ProcessSceneEndStatuses();
        activeActionValid = false;
        isReturningToHome = true;
        viewState = BattleViewState::ReturningHome;
        clashTimer = 0.0f;
        auto returnUnitHome = [this](BattleUnit& unit)
            {
                if (!unit.IsVisibleOnField())
                {
                    return;
                }

                unit.homePosition = ClampUnitPositionToBattleBounds(
                    unit,
                    unit.homePosition,
                    GetMotionImage(unit));
                const Vec2 start = unit.position;
                const Vec2 end = unit.homePosition;
                static std::mt19937 returnEffectGenerator(std::random_device{}());
                std::uniform_int_distribution<int> offsetDistribution(-12, 12);
                constexpr int effectCount = 5;
                constexpr float delayStep = 0.0675f;
                constexpr float effectDuration = 0.39f;
                for (int i = 0; i < effectCount; ++i)
                {
                    const float t = i / (float)(effectCount - 1);
                    Vec2 trailPosition
                    {
                        (int)std::lround(start.x + (end.x - start.x) * t) +
                            offsetDistribution(returnEffectGenerator),
                        (int)std::lround(start.y + (end.y - start.y) * t) +
                            offsetDistribution(returnEffectGenerator)
                    };
                    SpawnBattleEffect(
                        BattleEffectType::ReturnHome,
                        trailPosition,
                        effectDuration);
                    BattleEffectEvent& returnEffect = battleEffects.back();
                    returnEffect.startDelay = i * delayStep;
                    returnEffect.scale = 0.8f + t * 0.4f;
                }

                unit.position = unit.homePosition;
                unit.worldX = unit.position.x;
                unit.worldY = unit.position.y;
                RestoreDefaultFacing(unit);
                SetUnitMotion(unit, BattleUnitMotion::Standing);
            };
        for (BattleUnit& ally : allies)
        {
            returnUnitHome(ally);
        }
        for (BattleUnit& enemy : enemies)
        {
            returnUnitHome(enemy);
        }
        QueueBattleSound(BattleSoundCue::TurnEnd);
        battleLog = L"Turn end.";
        return;
    }

    cinematic = BattleCinematic();
    furiosoCinematic = FuriosoCinematic();
    activeAction = actionQueue.front();
    actionQueue.erase(actionQueue.begin());
    activeAction.actorDiceCursor = 0;
    activeAction.targetDiceCursor = 0;
    activeAction.actorPageRuntime.combatStarted = true;
    activeAction.targetPageRuntime.combatStarted =
        activeAction.isClash && activeAction.targetPageRuntime.id > 0;

    BattleUnit* actor = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    BattleUnit* target = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
    if (actor != nullptr && !actor->IsDead() &&
        activeAction.actorPageRuntime.IsAreaAttack() &&
        (target == nullptr || target->IsDead()))
    {
        std::vector<BattleUnit>& targetUnits = activeAction.actorIsAlly ? enemies : allies;
        for (int targetIndex = 0; targetIndex < (int)targetUnits.size(); ++targetIndex)
        {
            if (!targetUnits[targetIndex].IsDead())
            {
                activeAction.targetIndex = targetIndex;
                activeAction.targetSlotIndex = 0;
                target = &targetUnits[targetIndex];
                break;
            }
        }
    }
    if (actor == nullptr || target == nullptr || actor->IsDead() || target->IsDead())
    {
        StartNextAction();
        return;
    }
    if (actor->IsStaggered())
    {
        LogCombatEvent(
            L"StaggerInterrupt",
            actor,
            activeAction.actorSlotIndex,
            &activeAction.actorPageRuntime);
        battleLog = actor->character.name + L" is staggered.";
        StartNextAction();
        return;
    }
    LogCombatEvent(
        L"CombatStart",
        actor,
        activeAction.actorSlotIndex,
        &activeAction.actorPageRuntime);

    if (actor->character.corePage.id == 2001 &&
        activeAction.actorPageRuntime.id >= 2001 &&
        activeAction.actorPageRuntime.id <= 2010)
    {
        ++actor->blackSilenceUseStack;
        const bool powerNullified =
            stagePreset == BattleStagePreset::XiaoEgo &&
            xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo &&
            xiaoPhaseTurn % 2 == 1;
        if (actor->blackSilenceUseStack >= 3)
        {
            if (!powerNullified)
            {
                for (BattleDice& dice : activeAction.actorPageRuntime.dices)
                {
                    dice.minValue += 2;
                    dice.maxValue += 2;
                }
            }
            actor->blackSilenceUseStack = 0;
        }

        const int pageId = activeAction.actorPageRuntime.id;
        if (pageId >= 2001 && pageId <= 2009)
        {
            actor->usedBlackSilencePageIds.insert(pageId);
            if (actor->usedBlackSilencePageIds.size() == 9)
            {
                const bool alreadyAvailable =
                    std::any_of(actor->hand.begin(), actor->hand.end(),
                        [](const BattlePage& page) { return page.id == 2010; }) ||
                    std::any_of(actor->speedDiceSlots.begin(), actor->speedDiceSlots.end(),
                        [](const SpeedDiceSlot& slot)
                        {
                            return slot.hasPage && slot.equippedPage.id == 2010;
                        });
                if (!alreadyAvailable)
                {
                    SkillData* furioso = sceneManager->GetGameDataManager()->GetSkill(2010);
                    if (furioso != nullptr)
                    {
                        actor->hand.push_back(
                            sceneManager->GetGameDataManager()->CreateBattlePage(*furioso));
                    }
                }
            }
        }
        else if (pageId == 2010)
        {
            actor->usedBlackSilencePageIds.clear();
        }

        if (pageId == 2001 || pageId == 2003 || pageId == 2005)
        {
            actor->DrawPage();
        }
        if (pageId == 2003 || pageId == 2005)
        {
            actor->RecoverLight(3);
        }
    }

    if (target->IsStaggered())
    {
        activeAction.isClash = false;
        activeAction.targetUsesStoredDefence = false;
        activeAction.targetUsesStoredCounter = false;
        activeAction.targetPageRuntime = BattlePage();
    }

    actor->StoreCounterDice(activeAction.actorPageRuntime);
    activeAction.actorPageRuntime = activeAction.actorPageRuntime.WithoutCounterDice();
    if (activeAction.isClash && !activeAction.targetUsesStoredDefence && !activeAction.targetUsesStoredCounter)
    {
        if (activeAction.actorPageRuntime.id == 2004)
        {
            for (BattleDice& dice : activeAction.targetPageRuntime.dices)
            {
                dice.minValue = (std::max)(0, dice.minValue - 2);
                dice.maxValue = (std::max)(dice.minValue, dice.maxValue - 2);
            }
        }
        if (activeAction.targetPageRuntime.id == 2004)
        {
            for (BattleDice& dice : activeAction.actorPageRuntime.dices)
            {
                dice.minValue = (std::max)(0, dice.minValue - 2);
                dice.maxValue = (std::max)(dice.minValue, dice.maxValue - 2);
            }
        }
        target->StoreCounterDice(activeAction.targetPageRuntime);
        activeAction.targetPageRuntime = activeAction.targetPageRuntime.WithoutCounterDice();
        if (activeAction.targetPageRuntime.dices.empty())
        {
            activeAction.isClash = false;
            activeAction.targetPageRuntime = BattlePage();
        }
    }

    if (!activeAction.isClash && !target->IsStaggered() && !target->storedCounterDices.empty())
    {
        activeAction.isClash = true;
        activeAction.targetUsesStoredCounter = true;
        activeAction.targetUsesStoredDefence = false;
        activeAction.targetPageRuntime = target->storedCounterPage;
        if (activeAction.targetPageRuntime.name.empty())
        {
            activeAction.targetPageRuntime.name = L"Counter";
        }
        activeAction.targetPageRuntime.dices = target->storedCounterDices;
    }
    else if (!activeAction.isClash && !target->IsStaggered() && !target->storedDefenceDices.empty())
    {
        activeAction.isClash = true;
        activeAction.targetUsesStoredDefence = true;
        activeAction.targetUsesStoredCounter = false;
        activeAction.targetPageRuntime = target->storedDefencePage;
        if (activeAction.targetPageRuntime.name.empty())
        {
            activeAction.targetPageRuntime.name = L"Stored defence";
        }
        activeAction.targetPageRuntime.dices = target->storedDefenceDices;
    }
    activeAction.actorPageRuntime.equipped = true;
    activeAction.actorPageRuntime.combatStarted = true;
    activeAction.targetPageRuntime.equipped =
        activeAction.isClash && activeAction.targetPageRuntime.id > 0;
    activeAction.targetPageRuntime.combatStarted =
        activeAction.targetPageRuntime.equipped;
    if (activeAction.actorIsAlly)
    {
        int cost = activeAction.actorPageRuntime.cost;
        if (!cheatModeEnabled && actor->light < cost)
        {
            battleLog = L"Not enough light.";
            StartNextAction();
            return;
        }
        if (!cheatModeEnabled)
        {
            actor->light -= cost;
        }
    }

    activeActionValid = true;
    lastActorRoll = 0;
    lastTargetRoll = 0;
    lastDamage = 0;
    lastHitWasHeavy = false;
    hitStopRemaining = 0.0f;
    pendingActorMotion = BattleUnitMotion::Standing;
    pendingTargetMotion = BattleUnitMotion::Standing;
    lastActorPageName = activeAction.actorPageRuntime.name;
    lastTargetPageName = activeAction.isClash ? activeAction.targetPageRuntime.name : L"";
    lastActorFaceType = activeAction.actorPageRuntime.dices.empty()
        ? DiceFaceType::Slash
        : activeAction.actorPageRuntime.dices.front().faceType;
    lastTargetFaceType = activeAction.targetPageRuntime.dices.empty()
        ? DiceFaceType::Slash
        : activeAction.targetPageRuntime.dices.front().faceType;
    hitEffectStartTime = 0.0f;
    clashAllyIndex = activeAction.actorIsAlly ? activeAction.actorIndex : activeAction.targetIndex;
    clashEnemyIndex = activeAction.actorIsAlly ? activeAction.targetIndex : activeAction.actorIndex;
    clashTimer = 0.0f;

    if (!activeAction.actorPageRuntime.IsAreaAttack())
    {
        FaceUnitToward(*actor, *target);
        if (activeAction.isClash)
        {
            FaceUnitToward(*target, *actor);
        }
    }
    SetApproachTargets(*actor, *target);
    SpawnBattleEffect(BattleEffectType::ClashStart, *actor, 0.32f);
    SetUnitMotion(
        *actor,
        ShouldMoveActorForActiveAction() ? BattleUnitMotion::Move : BattleUnitMotion::Standing);
    SetUnitMotion(
        *target,
        ShouldMoveTargetForActiveAction() ? BattleUnitMotion::Move : BattleUnitMotion::Standing);
    viewState = BattleViewState::MovingToClash;
    battleLog = activeAction.isClash ? L"Clash start." : L"One-sided action.";
}

void BattleScene::RunClash()
{
    BattleUnit* ally = GetFirstLivingUnit(allies);
    BattleUnit* enemy = nullptr;
    if (selectedTargetEnemyIndex >= 0 && selectedTargetEnemyIndex < (int)enemies.size() && !enemies[selectedTargetEnemyIndex].IsDead())
    {
        enemy = &enemies[selectedTargetEnemyIndex];
    }
    else
    {
        enemy = GetFirstLivingUnit(enemies);
    }

    if (ally == nullptr || enemy == nullptr)
    {
        return;
    }

    int allyCardIndex = selectedCardIndex;
    if (allyCardIndex < 0 || allyCardIndex >= (int)ally->hand.size())
    {
        allyCardIndex = 0;
    }

    int enemyCardIndex = enemy->equippedPageIndex;
    if (enemyCardIndex < 0 || enemyCardIndex >= (int)enemy->hand.size())
    {
        enemyCardIndex = 0;
    }

    if (ally->hand.empty() || enemy->hand.empty() ||
        ally->hand[allyCardIndex].dices.empty() || enemy->hand[enemyCardIndex].dices.empty())
    {
        battleLog = L"No battle page dice.";
        return;
    }

    const BattleDice& allyDice = ally->hand[allyCardIndex].dices[0];
    const BattleDice& enemyDice = enemy->hand[enemyCardIndex].dices[0];
    int allyRoll = allyDice.Roll();
    int enemyRoll = enemyDice.Roll();

    if (allyRoll >= enemyRoll)
    {
        int damage = allyRoll - enemyRoll;
        if (damage <= 0)
        {
            damage = 1;
        }
        int hpDamage = enemy->ApplyHpResistance(damage, allyDice.faceType);
        int staggerDamage = enemy->ApplyStaggerResistance(damage, allyDice.faceType);
        enemy->TakeDamage(hpDamage);
        ApplyStaggerDamageWithPopup(*enemy, staggerDamage);
        battleLog = ally->character.name + L" wins clash: " +
            std::to_wstring(allyRoll) + L" vs " +
            std::to_wstring(enemyRoll) + L", damage " +
            std::to_wstring(hpDamage);
    }
    else
    {
        int damage = enemyRoll - allyRoll;
        int hpDamage = ally->ApplyHpResistance(damage, enemyDice.faceType);
        int staggerDamage = ally->ApplyStaggerResistance(damage, enemyDice.faceType);
        ally->TakeDamage(hpDamage);
        ApplyStaggerDamageWithPopup(*ally, staggerDamage);
        battleLog = enemy->character.name + L" wins clash: " +
            std::to_wstring(enemyRoll) + L" vs " +
            std::to_wstring(allyRoll) + L", damage " +
            std::to_wstring(hpDamage);
    }

    if (selectedTargetEnemyIndex >= 0 && selectedTargetEnemyIndex < (int)enemies.size())
    {
        arrowEnd = GetSpeedDiceCenter(enemies[selectedTargetEnemyIndex]);
    }
}

const std::vector<BattlePageEffect>& BattleScene::GetBattlePageEffects(
    const BattlePage& page) const
{
    static const std::vector<BattlePageEffect> none;
    static const std::map<int, std::vector<BattlePageEffect>> effectsByPageId =
    {
        { 1, { { BattlePageEffectTrigger::OnUse,
                 BattlePageEffectKind::RecoverLight, 1, false } } },
        { 2, { { BattlePageEffectTrigger::OnClashWin,
                 BattlePageEffectKind::RecoverStagger, 2, false } } },
        { 3, { { BattlePageEffectTrigger::OnUse,
                 BattlePageEffectKind::ApplyProtection, 1, false } } },
        { 4, { { BattlePageEffectTrigger::OnHit,
                 BattlePageEffectKind::ApplyVulnerable, 1, true } } },
        { 1003, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 1, true } } },
        { 1006, { { BattlePageEffectTrigger::SceneStart,
                    BattlePageEffectKind::RecoverLight, 1, false } } },
        { 1501, { { BattlePageEffectTrigger::OnClashWin,
                    BattlePageEffectKind::ApplyBleed, 2, true } } },
        { 1502, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 1, true } } },
        { 1503, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 1, true } } },
        { 1504, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 1, true } } },
        { 1506, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 1, true },
                  { BattlePageEffectTrigger::SceneStart,
                    BattlePageEffectKind::RecoverLight, 1, false } } },
        { 2003, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::RecoverStagger, 5, false } } },
        { 2005, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::BonusDamage, 3, true } } },
        { 3003, { { BattlePageEffectTrigger::OnUse,
                    BattlePageEffectKind::ApplyProtection, 1, false } } },
        { 3009, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyBleed, 2, true } } },
        { 4001, { { BattlePageEffectTrigger::OnClashWin,
                    BattlePageEffectKind::ApplyStrength, 1, false } } },
        { 4002, { { BattlePageEffectTrigger::OnClashLose,
                    BattlePageEffectKind::ApplyProtection, 1, false } } },
        { 4006, { { BattlePageEffectTrigger::OnHit,
                    BattlePageEffectKind::ApplyFeeble, 1, true } } },
        { 4007, { { BattlePageEffectTrigger::OnDiceRoll,
                    BattlePageEffectKind::RecoverStagger, 1, false } } }
    };

    auto found = effectsByPageId.find(page.id);
    return found != effectsByPageId.end() ? found->second : none;
}

int BattleScene::ApplyBattlePageEffects(
    const BattlePage& page,
    BattlePageEffectTrigger trigger,
    BattleUnit& user,
    BattleUnit& target)
{
    int bonusDamage = 0;
    auto addStatus = [](BattleUnit& unit, StatusEffectType type, int amount)
        {
            if (unit.character.corePage.id == 1103 &&
                (type == StatusEffectType::Feeble || type == StatusEffectType::Bleed))
            {
                amount = (amount + 1) / 2;
            }
            if (amount <= 0)
            {
                return;
            }
            for (StatusEffect& status : unit.statuses)
            {
                if (status.type == type)
                {
                    status.stack += amount;
                    status.duration = (std::max)(status.duration, 2);
                    return;
                }
            }
            unit.statuses.push_back({ type, amount, 2 });
        };

    for (const BattlePageEffect& effect : GetBattlePageEffects(page))
    {
        if (effect.trigger != trigger || effect.amount <= 0)
        {
            continue;
        }

        BattleUnit& recipient = effect.applyToTarget ? target : user;
        switch (effect.kind)
        {
        case BattlePageEffectKind::RecoverStagger:
            recipient.RecoverStagger(effect.amount);
            break;
        case BattlePageEffectKind::RecoverLight:
            recipient.RecoverLight(effect.amount);
            break;
        case BattlePageEffectKind::ApplyStrength:
            addStatus(recipient, StatusEffectType::Strength, effect.amount);
            break;
        case BattlePageEffectKind::ApplyFeeble:
            addStatus(recipient, StatusEffectType::Feeble, effect.amount);
            break;
        case BattlePageEffectKind::ApplyProtection:
            addStatus(recipient, StatusEffectType::Protection, effect.amount);
            break;
        case BattlePageEffectKind::ApplyVulnerable:
            addStatus(recipient, StatusEffectType::Vulnerable, effect.amount);
            break;
        case BattlePageEffectKind::ApplyBleed:
            addStatus(recipient, StatusEffectType::Bleed, effect.amount);
            break;
        case BattlePageEffectKind::BonusDamage:
            bonusDamage += effect.amount;
            break;
        }
        LogCombatEvent(L"TriggeredEffect", &recipient, -1, &page);
    }
    return bonusDamage;
}

bool BattleScene::ResolveCurrentActionDice(BattleUnit& actor, BattleUnit& target)
{
    consumeActorDice = true;
    consumeTargetDice = true;
    lastDamageOnActor = false;
    lastResistanceText.clear();

    BattlePage* actorPage = &activeAction.actorPageRuntime;
    auto applyBleedOnAttackRoll = [](BattleUnit& unit, const BattleDice& dice)
        {
            if (dice.IsDefence())
            {
                return;
            }

            for (StatusEffect& status : unit.statuses)
            {
                if (status.type != StatusEffectType::Bleed || status.stack <= 0)
                {
                    continue;
                }

                unit.TakeDamage(status.stack);
                if (status.stack > 2)
                {
                    status.stack = (status.stack * 2 + 2) / 3;
                }
                break;
            }

            unit.statuses.erase(
                std::remove_if(
                    unit.statuses.begin(),
                    unit.statuses.end(),
                    [](const StatusEffect& status)
                    {
                        return status.type == StatusEffectType::Bleed && status.stack <= 0;
                    }),
                unit.statuses.end());
        };
    auto applyBlackSilenceHit = [](
        BattleUnit& user,
        BattleUnit& victim,
        const BattlePage& page,
        int diceIndex,
        const BattleDice& dice)
        {
            if (user.character.corePage.id != 2001)
            {
                return;
            }
            if (page.id == 2002 &&
                dice.faceType == DiceFaceType::Slash &&
                diceIndex == (int)page.dices.size() - 1)
            {
                victim.AddNextBuff(StatusEffectType::Bleed, 2);
            }
            else if (page.id == 2007 && dice.faceType == DiceFaceType::Slash)
            {
                user.AddNextBuff(StatusEffectType::Strength, 1);
            }
            else if (page.id == 2010)
            {
                victim.AddNextBuff(StatusEffectType::Bleed, 5);
                victim.AddNextBuff(StatusEffectType::Vulnerable, 3);
            }
        };
    if (actorPage->IsAreaAttack())
    {
        return ResolveAreaAttackDice(actor, target);
    }
    if (!activeAction.hasAppliedOnUseEffects &&
        !activeAction.actorPageRuntime.destroyedByMassAttack)
    {
        ApplyBattlePageEffects(
            *actorPage,
            BattlePageEffectTrigger::OnUse,
            actor,
            target);
        activeAction.hasAppliedOnUseEffects = true;
        activeAction.actorPageRuntime.used = true;
        LogCombatEvent(
            L"OnUse",
            &actor,
            activeAction.actorSlotIndex,
            actorPage);
    }
    if (activeAction.actorDiceCursor >= (int)actorPage->dices.size())
    {
        return false;
    }
    if (actor.IsStaggered())
    {
        return false;
    }

    const BattleDice& actorDice = actorPage->dices[activeAction.actorDiceCursor];
    lastActorPageName = actorPage->name;
    lastActorFaceType = actorDice.faceType;

    if (target.IsStaggered())
    {
        activeAction.isClash = false;
        activeAction.targetUsesStoredDefence = false;
        activeAction.targetUsesStoredCounter = false;
        activeAction.targetPageRuntime = BattlePage();
        activeAction.targetDiceCursor = 0;
    }

    BattlePage* targetPage = nullptr;
    if (activeAction.isClash && !activeAction.targetPageRuntime.dices.empty())
    {
        targetPage = &activeAction.targetPageRuntime;
    }
    if (targetPage != nullptr)
    {
        lastTargetPageName = targetPage->name;
        if (!activeAction.hasAppliedTargetOnUseEffects)
        {
            ApplyBattlePageEffects(
                *targetPage,
                BattlePageEffectTrigger::OnUse,
                target,
                actor);
            activeAction.hasAppliedTargetOnUseEffects = true;
        }
    }

    if (targetPage == nullptr || activeAction.targetDiceCursor >= (int)targetPage->dices.size())
    {
        if (actorDice.IsDefence())
        {
            actor.storedDefenceDices.push_back(actorDice);
            if (actor.storedDefencePage.name.empty())
            {
                actor.storedDefencePage = *actorPage;
                actor.storedDefencePage.dices.clear();
            }
            actor.storedDefencePage.dices.push_back(actorDice);
            battleLog = L"Defence die stored.";
            lastActorRoll = 0;
            lastTargetRoll = 0;
            lastDamage = 0;
            lastActorPageName = L"";
            lastTargetPageName = L"";
            SetUnitMotion(actor, BattleUnitMotion::Standing);
            SetUnitMotion(target, BattleUnitMotion::Standing);
            return true;
        }

        applyBleedOnAttackRoll(actor, actorDice);
        if (actor.IsDead())
        {
            return false;
        }
        int actorRoll = actorDice.Roll();
        ApplyBattlePageEffects(
            *actorPage,
            BattlePageEffectTrigger::OnDiceRoll,
            actor,
            target);
        lastActorRoll = actorRoll;
        lastTargetRoll = 0;
        SetUnitMotion(actor, GetPageDiceMotion(
            actor, *actorPage, activeAction.actorDiceCursor, actorDice.faceType));
        SetUnitMotion(target, BattleUnitMotion::Damaged);
        lastResistanceText = GetResistanceDisplayText(target.GetHpResistance(actorDice.faceType));
        int bonusDamage = ApplyBattlePageEffects(
            *actorPage,
            BattlePageEffectTrigger::OnHit,
            actor,
            target);
        int damage = target.ApplyHpResistance(actorRoll + bonusDamage, actorDice.faceType);
        int staggerDamage = target.ApplyStaggerResistance(actorRoll + bonusDamage, actorDice.faceType);
        lastDamage = damage;
        activeAction.actorPageRuntime.hit = damage > 0;
        target.TakeDamage(damage);
        ApplyStaggerDamageWithPopup(target, staggerDamage);
        applyBlackSilenceHit(
            actor,
            target,
            *actorPage,
            activeAction.actorDiceCursor,
            actorDice);
        ApplyHitKnockback(actor, target);
        actor.AddEmotionCoins(1);
        if (target.IsDead())
        {
            actor.AddEmotionCoins(3);
        }
        battleLog = L"One-sided attack: " + std::to_wstring(actorRoll);
        LogCombatEvent(
            L"DiceResult",
            &actor,
            activeAction.actorSlotIndex,
            actorPage,
            actorRoll,
            0);
        return true;
    }

    const BattleDice& targetDice = targetPage->dices[activeAction.targetDiceCursor];
    lastTargetFaceType = targetDice.faceType;
    applyBleedOnAttackRoll(actor, actorDice);
    applyBleedOnAttackRoll(target, targetDice);
    if (actor.IsDead() || target.IsDead())
    {
        return false;
    }
    int actorRoll = actorDice.Roll();
    int targetRoll = targetDice.Roll();
    ApplyBattlePageEffects(
        *actorPage,
        BattlePageEffectTrigger::OnDiceRoll,
        actor,
        target);
    ApplyBattlePageEffects(
        *targetPage,
        BattlePageEffectTrigger::OnDiceRoll,
        target,
        actor);
    lastActorRoll = actorRoll;
    lastTargetRoll = targetRoll;
    LogCombatEvent(
        L"DiceResult",
        &actor,
        activeAction.actorSlotIndex,
        actorPage,
        actorRoll,
        targetRoll);
    lastDamage = 0;
    bool actorDefence = actorDice.IsDefence();
    bool targetDefence = targetDice.IsDefence();
    bool actorBlock = actorDice.IsBlock();
    bool targetBlock = targetDice.IsBlock();
    bool actorEvade = actorDice.IsEvade();
    bool targetEvade = targetDice.IsEvade();
    bool actorRanged = actorPage->IsRanged();
    bool targetRanged = targetPage->IsRanged();
    BattleUnitMotion actorDiceMotion = GetPageDiceMotion(
        actor, *actorPage, activeAction.actorDiceCursor, actorDice.faceType);
    BattleUnitMotion targetDiceMotion = GetPageDiceMotion(
        target, *targetPage, activeAction.targetDiceCursor, targetDice.faceType);
    auto triggerReverseScale = [&](BattleUnit& loser, const BattlePage& loserPage)
        {
            if (!activeAction.isClash ||
                loser.enemyId != 4103 ||
                loserPage.id != 3010 ||
                loser.reverseScaleTriggeredThisScene)
            {
                return;
            }
            loser.TakeStaggerDamage(70);
            loser.pendingStrength += 4;
            loser.pendingEndurance += 4;
            loser.reverseScaleTriggeredThisScene = true;
            LogCombatEvent(
                L"ReverseScaleTriggered",
                &loser,
                -1,
                &loserPage,
                70,
                0);
        };

    if (actorRoll > targetRoll)
    {
        triggerReverseScale(target, *targetPage);
        ApplyBattlePageEffects(
            *actorPage,
            BattlePageEffectTrigger::OnClashWin,
            actor,
            target);
        ApplyBattlePageEffects(
            *targetPage,
            BattlePageEffectTrigger::OnClashLose,
            target,
            actor);
        actor.AddEmotionCoins(1);
        if (!actorDefence && !targetDefence && !actorRanged && targetRanged)
        {
            BattleDice reusedDice = actorDice;
            actorPage->dices.push_back(reusedDice);
            SetUnitMotion(actor, actorDiceMotion);
            SetUnitMotion(target, targetDiceMotion);
            battleLog = L"Melee die deflects ranged die and moves to queue end.";
            return true;
        }
        if (actorDefence)
        {
            SetUnitMotion(target, targetDiceMotion);
            SetUnitMotion(actor, actorDiceMotion);
            if (actorEvade)
            {
                actor.RecoverStagger(actorRoll);
                if (!targetDefence)
                {
                    consumeActorDice = false;
                }
                battleLog = L"Evade wins: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
            }
            else
            {
                int staggerDamage = targetRanged
                    ? 0
                    : (targetDefence ? actorRoll : (std::max)(0, actorRoll - targetRoll));
                ApplyStaggerDamageWithPopup(target, staggerDamage);
                lastDamage = staggerDamage;
                battleLog = L"Block wins: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
            }
        }
        else
        {
            SetUnitMotion(actor, actorDiceMotion);
            SetUnitMotion(target, targetDefence ? targetDiceMotion : BattleUnitMotion::Damaged);
            int baseDamage = targetBlock ? actorRoll - targetRoll : actorRoll;
            baseDamage += ApplyBattlePageEffects(
                *actorPage,
                BattlePageEffectTrigger::OnHit,
                actor,
                target);
            lastResistanceText = GetResistanceDisplayText(target.GetHpResistance(actorDice.faceType));
            int damage = target.ApplyHpResistance(baseDamage, actorDice.faceType);
            int staggerDamage = target.ApplyStaggerResistance(baseDamage, actorDice.faceType);
            lastDamage = damage;
            target.TakeDamage(damage);
            ApplyStaggerDamageWithPopup(target, staggerDamage);
            applyBlackSilenceHit(
                actor,
                target,
                *actorPage,
                activeAction.actorDiceCursor,
                actorDice);
            if (actorPage->id == 2009 && activeAction.actorDiceCursor == 0)
            {
                ++activeAction.targetDiceCursor;
            }
            else if (actorPage->id == 2010)
            {
                activeAction.targetDiceCursor = (int)targetPage->dices.size();
            }
            ApplyHitKnockback(actor, target);
            if (target.IsDead())
            {
                actor.AddEmotionCoins(3);
            }
            battleLog = L"Attack wins: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
        }
    }
    else if (actorRoll < targetRoll)
    {
        triggerReverseScale(actor, *actorPage);
        ApplyBattlePageEffects(
            *targetPage,
            BattlePageEffectTrigger::OnClashWin,
            target,
            actor);
        ApplyBattlePageEffects(
            *actorPage,
            BattlePageEffectTrigger::OnClashLose,
            actor,
            target);
        target.AddEmotionCoins(1);
        if (!actorDefence && !targetDefence && actorRanged && !targetRanged)
        {
            BattleDice reusedDice = targetDice;
            targetPage->dices.push_back(reusedDice);
            SetUnitMotion(actor, actorDiceMotion);
            SetUnitMotion(target, targetDiceMotion);
            battleLog = L"Melee die deflects ranged die and moves to queue end.";
            return true;
        }
        if (activeAction.targetUsesStoredCounter)
        {
            consumeTargetDice = false;
        }
        if (targetDefence)
        {
            SetUnitMotion(actor, actorDiceMotion);
            SetUnitMotion(target, targetDiceMotion);
            if (targetEvade)
            {
                target.RecoverStagger(targetRoll);
                if (!actorDefence)
                {
                    consumeTargetDice = false;
                }
                battleLog = L"Evade wins: " + std::to_wstring(targetRoll) + L" vs " + std::to_wstring(actorRoll);
            }
            else
            {
                int staggerDamage = actorRanged
                    ? 0
                    : (actorDefence ? targetRoll : (std::max)(0, targetRoll - actorRoll));
                ApplyStaggerDamageWithPopup(actor, staggerDamage);
                lastDamage = staggerDamage;
                lastDamageOnActor = true;
                battleLog = L"Block wins: " + std::to_wstring(targetRoll) + L" vs " + std::to_wstring(actorRoll);
            }
        }
        else
        {
            SetUnitMotion(target, targetDiceMotion);
            if (activeAction.targetUsesStoredCounter && actorRanged)
            {
                SetUnitMotion(actor, actorDiceMotion);
                lastDamage = 0;
                battleLog = L"Counter deflects ranged attack without retaliation damage.";
                return true;
            }
            if (actorDefence)
            {
                SetUnitMotion(actor, actorDiceMotion);
                int baseDamage = actorBlock ? targetRoll - actorRoll : targetRoll;
                baseDamage += ApplyBattlePageEffects(
                    *targetPage,
                    BattlePageEffectTrigger::OnHit,
                    target,
                    actor);
                lastResistanceText = GetResistanceDisplayText(actor.GetHpResistance(targetDice.faceType));
                int damage = actor.ApplyHpResistance(baseDamage, targetDice.faceType);
                int staggerDamage = actor.ApplyStaggerResistance(baseDamage, targetDice.faceType);
                lastDamage = damage;
                lastDamageOnActor = true;
                actor.TakeDamage(damage);
                ApplyStaggerDamageWithPopup(actor, staggerDamage);
                applyBlackSilenceHit(
                    target,
                    actor,
                    *targetPage,
                    activeAction.targetDiceCursor,
                    targetDice);
                if (targetPage->id == 2009 && activeAction.targetDiceCursor == 0)
                {
                    ++activeAction.actorDiceCursor;
                }
                else if (targetPage->id == 2010)
                {
                    activeAction.actorDiceCursor = (int)actorPage->dices.size();
                }
                ApplyHitKnockback(target, actor);
                battleLog = L"Defence loses: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
            }
            else
            {
                SetUnitMotion(actor, BattleUnitMotion::Damaged);
                lastResistanceText = GetResistanceDisplayText(actor.GetHpResistance(targetDice.faceType));
                int bonusDamage = ApplyBattlePageEffects(
                    *targetPage,
                    BattlePageEffectTrigger::OnHit,
                    target,
                    actor);
                int damage = actor.ApplyHpResistance(targetRoll + bonusDamage, targetDice.faceType);
                int staggerDamage = actor.ApplyStaggerResistance(targetRoll + bonusDamage, targetDice.faceType);
                lastDamage = damage;
                lastDamageOnActor = true;
                actor.TakeDamage(damage);
                ApplyStaggerDamageWithPopup(actor, staggerDamage);
                applyBlackSilenceHit(
                    target,
                    actor,
                    *targetPage,
                    activeAction.targetDiceCursor,
                    targetDice);
                if (targetPage->id == 2009 && activeAction.targetDiceCursor == 0)
                {
                    ++activeAction.actorDiceCursor;
                }
                else if (targetPage->id == 2010)
                {
                    activeAction.actorDiceCursor = (int)actorPage->dices.size();
                }
                ApplyHitKnockback(target, actor);
                if (actor.IsDead())
                {
                    target.AddEmotionCoins(3);
                }
                battleLog = L"Attack loses: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
            }
        }
    }
    else
    {
        actor.AddEmotionCoins(1);
        target.AddEmotionCoins(1);
        SetUnitMotion(actor, actorDiceMotion);
        SetUnitMotion(target, targetDiceMotion);
        battleLog = L"Draw: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
    }

    return true;
}

bool BattleScene::ResolveAreaAttackDice(BattleUnit& actor, BattleUnit& primaryTarget)
{
    BattlePage& areaPage = activeAction.actorPageRuntime;
    if (areaPage.dices.empty())
    {
        return false;
    }

    std::vector<int> areaRolls;
    areaRolls.reserve(areaPage.dices.size());
    for (const BattleDice& dice : areaPage.dices)
    {
        areaRolls.push_back(dice.Roll());
    }
    ApplyBattlePageEffects(
        areaPage,
        BattlePageEffectTrigger::OnDiceRoll,
        actor,
        primaryTarget);

    std::vector<BattleUnit>& victims = activeAction.actorIsAlly ? enemies : allies;
    int primaryDamage = 0;
    bool primaryHit = false;

    auto findDefenceSlot = [&](BattleUnit& victim, int victimIndex) -> int
        {
            if (victimIndex == activeAction.targetIndex)
            {
                const SpeedDiceSlot* preferred = GetSpeedDiceSlot(victim, activeAction.targetSlotIndex);
                if (preferred != nullptr && preferred->hasPage && !preferred->resolved &&
                    !preferred->equippedPage.IsAreaAttack())
                {
                    return activeAction.targetSlotIndex;
                }
            }

            int bestSlot = -1;
            int bestSpeed = -1;
            for (int slotIndex = 0; slotIndex < (int)victim.speedDiceSlots.size(); ++slotIndex)
            {
                const SpeedDiceSlot& slot = victim.speedDiceSlots[slotIndex];
                if (!slot.hasPage || slot.resolved || slot.equippedPage.IsAreaAttack())
                {
                    continue;
                }
                if (slot.speedValue > bestSpeed)
                {
                    bestSpeed = slot.speedValue;
                    bestSlot = slotIndex;
                }
            }
            return bestSlot;
        };

    auto updateQueuedVictimAction = [&](int victimIndex, int slotIndex, const BattlePage* survivingPage)
        {
            bool victimIsAlly = !activeAction.actorIsAlly;
            actionQueue.erase(
                std::remove_if(
                    actionQueue.begin(),
                    actionQueue.end(),
                    [&](BattleAction& queued)
                    {
                        if (queued.actorIsAlly != victimIsAlly ||
                            queued.actorIndex != victimIndex ||
                            queued.actorSlotIndex != slotIndex)
                        {
                            return false;
                        }
                        if (survivingPage == nullptr || survivingPage->dices.empty())
                        {
                            queued.actorPageRuntime.destroyedByMassAttack = true;
                            queued.actorPageRuntime.consumed = true;
                            LogCombatEvent(
                                L"MassAttackDestroyed",
                                &victims[victimIndex],
                                slotIndex,
                                &queued.actorPageRuntime,
                                -1,
                                -1,
                                true);
                            return true;
                        }
                        queued.actorPageRuntime = *survivingPage;
                        return false;
                    }),
                actionQueue.end());
        };

    for (int victimIndex = 0; victimIndex < (int)victims.size(); ++victimIndex)
    {
        BattleUnit& victim = victims[victimIndex];
        if (victim.IsDead())
        {
            continue;
        }

        int defenceSlotIndex = findDefenceSlot(victim, victimIndex);
        SpeedDiceSlot* defenceSlot = GetSpeedDiceSlot(victim, defenceSlotIndex);
        BattlePage* defencePage =
            defenceSlot != nullptr && defenceSlot->hasPage ? &defenceSlot->equippedPage : nullptr;
        bool destroyDefencePage = false;
        std::vector<int> destroyedDiceIndices;
        int victimDamage = 0;

        if (areaPage.areaAttackType == AreaAttackType::Summation)
        {
            int defenceSum = 0;
            if (defencePage != nullptr)
            {
                for (const BattleDice& defenceDice : defencePage->dices)
                {
                    defenceSum += defenceDice.Roll();
                }
            }

            int attackRoll = areaRolls.front();
            if (defencePage == nullptr || attackRoll > defenceSum)
            {
                const BattleDice& areaDice = areaPage.dices.front();
                int bonusDamage = ApplyBattlePageEffects(
                    areaPage,
                    BattlePageEffectTrigger::OnHit,
                    actor,
                    victim);
                int damage = victim.ApplyHpResistance(
                    attackRoll + bonusDamage,
                    areaDice.faceType);
                int staggerDamage = victim.ApplyStaggerResistance(
                    attackRoll + bonusDamage,
                    areaDice.faceType);
                victim.TakeDamage(damage);
                ApplyStaggerDamageWithPopup(victim, staggerDamage);
                victimDamage += damage;
                destroyDefencePage = defencePage != nullptr;
            }
        }
        else
        {
            for (int diceIndex = 0; diceIndex < (int)areaPage.dices.size(); ++diceIndex)
            {
                bool areaWins = defencePage == nullptr || diceIndex >= (int)defencePage->dices.size();
                if (!areaWins)
                {
                    areaWins = areaRolls[diceIndex] > defencePage->dices[diceIndex].Roll();
                }
                if (!areaWins)
                {
                    continue;
                }

                const BattleDice& areaDice = areaPage.dices[diceIndex];
                int bonusDamage = ApplyBattlePageEffects(
                    areaPage,
                    BattlePageEffectTrigger::OnHit,
                    actor,
                    victim);
                int damage = victim.ApplyHpResistance(
                    areaRolls[diceIndex] + bonusDamage,
                    areaDice.faceType);
                int staggerDamage = victim.ApplyStaggerResistance(
                    areaRolls[diceIndex] + bonusDamage,
                    areaDice.faceType);
                victim.TakeDamage(damage);
                ApplyStaggerDamageWithPopup(victim, staggerDamage);
                victimDamage += damage;
                if (defencePage != nullptr && diceIndex < (int)defencePage->dices.size())
                {
                    destroyedDiceIndices.push_back(diceIndex);
                }
            }
        }

        if (defencePage != nullptr)
        {
            if (destroyDefencePage)
            {
                victim.discardPile.push_back(*defencePage);
                defenceSlot->ClearAssignment();
                defenceSlot->resolved = true;
                updateQueuedVictimAction(victimIndex, defenceSlotIndex, nullptr);
            }
            else if (!destroyedDiceIndices.empty())
            {
                std::sort(destroyedDiceIndices.rbegin(), destroyedDiceIndices.rend());
                for (int diceIndex : destroyedDiceIndices)
                {
                    defencePage->dices.erase(defencePage->dices.begin() + diceIndex);
                }
                if (defencePage->dices.empty())
                {
                    victim.discardPile.push_back(*defencePage);
                    defenceSlot->ClearAssignment();
                    defenceSlot->resolved = true;
                    updateQueuedVictimAction(victimIndex, defenceSlotIndex, nullptr);
                }
                else
                {
                    updateQueuedVictimAction(victimIndex, defenceSlotIndex, defencePage);
                }
            }
        }

        if (&victim == &primaryTarget)
        {
            primaryDamage = victimDamage;
            primaryHit = victimDamage > 0;
        }
        if (areaPage.id == 3019 && victimDamage > 0)
        {
            bool foundBurn = false;
            for (StatusEffect& status : victim.statuses)
            {
                if (status.type == StatusEffectType::Burn)
                {
                    status.stack += 8;
                    status.duration = (std::max)(status.duration, 2);
                    foundBurn = true;
                    break;
                }
            }
            if (!foundBurn)
            {
                victim.statuses.push_back({ StatusEffectType::Burn, 8, 2 });
            }
        }
    }

    if (!activeAction.hasAppliedOnUseEffects &&
        !activeAction.actorPageRuntime.destroyedByMassAttack)
    {
        ApplyBattlePageEffects(
            areaPage,
            BattlePageEffectTrigger::OnUse,
            actor,
            primaryTarget);
        activeAction.hasAppliedOnUseEffects = true;
        activeAction.actorPageRuntime.used = true;
        LogCombatEvent(
            L"OnUseAfterMassAttack",
            &actor,
            activeAction.actorSlotIndex,
            &areaPage);
    }

    lastActorRoll = areaRolls.front();
    lastTargetRoll = 0;
    lastDamage = primaryDamage;
    lastDamageOnActor = false;
    lastActorPageName = areaPage.name;
    lastTargetPageName.clear();
    lastActorFaceType = areaPage.dices.front().faceType;
    SetUnitMotion(actor, GetPageDiceMotion(actor, areaPage, 0, lastActorFaceType));
    SetUnitMotion(primaryTarget, primaryHit ? BattleUnitMotion::Damaged : BattleUnitMotion::Standing);
    activeAction.actorDiceCursor = (int)areaPage.dices.size() - 1;
    activeAction.targetDiceCursor = 0;
    consumeTargetDice = false;
    battleLog = areaPage.areaAttackType == AreaAttackType::Summation
        ? L"Summation area attack."
        : L"Individual area attack.";
    return true;
}

Vec2 BattleScene::GetSpeedDiceCenter(const BattleUnit& unit, int slotIndex) const
{
    RECT diceRect = GetSpeedDiceRect(unit, slotIndex);
    int x = (diceRect.left + diceRect.right) / 2;
    int y = (diceRect.top + diceRect.bottom) / 2;
    return
    {
        x,
        y
    };
}

bool BattleScene::HasLivingUnit(const std::vector<BattleUnit>& units) const
{
    for (const BattleUnit& unit : units)
    {
        if (!unit.IsDead())
        {
            return true;
        }
    }

    return false;
}

BattleUnit* BattleScene::GetFirstLivingUnit(std::vector<BattleUnit>& units)
{
    for (BattleUnit& unit : units)
    {
        if (!unit.IsDead())
        {
            return &unit;
        }
    }

    return nullptr;
}

const wchar_t* BattleScene::GetPhaseText() const
{
    switch (phase)
    {
    case BattlePhase::StageStart:
        return L"StageStart";
    case BattlePhase::TurnStart:
        return L"TurnStart";
    case BattlePhase::DiceRoll:
        return L"DiceRoll";
    case BattlePhase::Select:
        return L"Select";
    case BattlePhase::Clash:
        return L"Clash";
    case BattlePhase::TurnEnd:
        return L"TurnEnd";
    case BattlePhase::StageEnd:
        return L"StageEnd";

    case BattlePhase::Victory:
        return L"Victory";
    case BattlePhase::Defeat:
        return L"Defeat";
    default:
        return L"Unknown";
    }
}

