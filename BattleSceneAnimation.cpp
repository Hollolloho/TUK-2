#include "BattleScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"
#include "SoundManager.h"
#include "GameDataManager.h"
#include "SkillData.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr bool kUseImpactPause = true;
    constexpr float kNormalHitStop = 0.07f;
    constexpr float kHeavyHitStop = 0.11f;
    constexpr float kGuardHitStop = 0.04f;
    constexpr float kApproachEndTime = 0.28f;
    constexpr float kDiceRollTime = 0.32f;
    constexpr float kMotionStartTime = 0.36f;
    constexpr float kMotionEndTime = 0.68f;
}
void BattleScene::StartClashAnimation()
{
    if (isClashAnimating || isReturningToHome)
    {
        return;
    }

    BuildActionQueue();
    if (actionQueue.empty())
    {
        battleLog = L"No actions.";
        return;
    }

    isClashAnimating = true;
    phase = BattlePhase::Clash;
    isTargeting = false;
    isTargetLocked = false;
    HideSpeedDicePagePopup();
    if (sceneManager->GetSoundManager() != nullptr)
    {
        sceneManager->GetSoundManager()->Play(L"Asset\\Audio\\SpeedDice_Roll.ogg");
    }
    QueueBattleSound(BattleSoundCue::ClashStart);
    StartNextAction();
}

void BattleScene::UpdateClashAnimation(DeltaTime deltaTime)
{
    auto moveToward = [deltaTime](Vec2& current, const Vec2& target, float timeRemaining)
        {
            if (deltaTime <= 0.0f ||
                (current.x == target.x && current.y == target.y))
            {
                return;
            }

            float progress = timeRemaining <= deltaTime
                ? 1.0f
                : std::clamp(deltaTime / timeRemaining, 0.0f, 1.0f);
            auto advanceAxis = [progress](int currentValue, int targetValue)
                {
                    int distance = targetValue - currentValue;
                    if (distance == 0 || progress >= 1.0f)
                    {
                        return targetValue;
                    }
                    return currentValue + (int)std::lround(distance * progress);
                };

            current.x = advanceAxis(current.x, target.x);
            current.y = advanceAxis(current.y, target.y);
        };
    auto syncWorld = [](BattleUnit& unit)
        {
            unit.worldX = unit.position.x;
            unit.worldY = unit.position.y;
        };

    if (isReturningToHome)
    {
        viewState = BattleViewState::ReturningHome;
        clashTimer += deltaTime;
        if (clashTimer >= 0.7875f)
        {
            isReturningToHome = false;
            isClashAnimating = false;
            StartNewTurn();
        }
        return;
    }

    if (!isClashAnimating || !activeActionValid)
    {
        return;
    }

    clashTimer += deltaTime;
    BattleUnit* actorPtr = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    BattleUnit* targetPtr = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
    if (actorPtr == nullptr || targetPtr == nullptr)
    {
        StartNextAction();
        return;
    }
    BattleUnit& actor = *actorPtr;
    BattleUnit& target = *targetPtr;

    if (activeAction.actorPageRuntime.id == 2010)
    {
        if (!furiosoCinematic.active)
        {
            StartFuriosoCinematic(actor, target);
        }
        if (UpdateFuriosoCinematic(deltaTime, actor, target))
        {
            return;
        }
    }

    const bool shouldMoveActor = ShouldMoveActorForActiveAction();
    const bool shouldMoveTarget = ShouldMoveTargetForActiveAction();
    const bool hasApproachMovement = shouldMoveActor || shouldMoveTarget;
    const bool isFollowUpDice =
        activeAction.actorDiceCursor > 0 ||
        activeAction.targetDiceCursor > 0;

    float approachEndTime = hasApproachMovement ? kApproachEndTime : 0.06f;
    float diceRollTime = hasApproachMovement ? kDiceRollTime : 0.10f;
    float motionStartTime = hasApproachMovement ? kMotionStartTime : 0.14f;
    float motionEndTime = hasApproachMovement ? kMotionEndTime : 0.48f;
    if (isFollowUpDice)
    {
        approachEndTime = 0.08f;
        diceRollTime = 0.12f;
        motionStartTime = 0.16f;
        motionEndTime = 0.48f;
    }
    if (activeAction.actorPageRuntime.id == 2005)
    {
        motionStartTime += 0.25f;
        motionEndTime += 0.25f;
    }

    if (clashTimer <= deltaTime)
    {
        std::wstring timingLog =
            L"[Timing] page=" + activeAction.actorPageRuntime.name +
            L" approach=" + std::to_wstring(approachEndTime) +
            L" dice=" + std::to_wstring(diceRollTime) +
            L" motionStart=" + std::to_wstring(motionStartTime) +
            L" end=" + std::to_wstring(motionEndTime) +
            L" followUp=" + std::to_wstring(isFollowUpDice ? 1 : 0) +
            L" ranged=" +
                std::to_wstring(activeAction.actorPageRuntime.IsRanged() ? 1 : 0) +
            L" area=" +
                std::to_wstring(activeAction.actorPageRuntime.IsAreaAttack() ? 1 : 0) +
            L"\n";
        OutputDebugStringW(timingLog.c_str());
    }

    if (cinematic.playing && cinematic.damageApplied)
    {
        return;
    }

    if (clashTimer < approachEndTime)
    {
        viewState = BattleViewState::MovingToClash;
        float approachTimeRemaining =
            (std::max)(deltaTime, approachEndTime - clashTimer + deltaTime);
        if (shouldMoveActor)
        {
            moveToward(actor.position, actor.targetPosition, approachTimeRemaining);
        }
        if (shouldMoveTarget)
        {
            moveToward(target.position, target.targetPosition, approachTimeRemaining);
        }
        syncWorld(actor);
        syncWorld(target);
        return;
    }

    if (!hasResolvedActionDice)
    {
        hasArrivedForActiveAction = true;
        if (shouldMoveActor)
        {
            actor.position = actor.targetPosition;
        }
        if (shouldMoveTarget)
        {
            target.position = target.targetPosition;
        }
        syncWorld(actor);
        syncWorld(target);
    }

    if (clashTimer >= diceRollTime && !hasResolvedActionDice)
    {
        viewState = BattleViewState::ResolvingDice;
        if (IsActiveActionXiaoTaotie())
        {
            if (!cinematic.started)
            {
                StartXiaoTaotieCinematic();
            }
            const float damageTime =
                cinematic.totalFrames > 0
                ? cinematic.duration *
                    (cinematic.totalFrames >= 120 ? 80.0f : 30.0f) /
                    cinematic.totalFrames
                : cinematic.duration;
            if (cinematic.playing && cinematic.elapsed < damageTime)
            {
                clashTimer = diceRollTime;
                return;
            }
        }
        else if (IsActiveActionXiaoPo())
        {
            if (!cinematic.started)
            {
                StartXiaoPoCinematic();
            }
            if (cinematic.playing)
            {
                clashTimer = diceRollTime;
                return;
            }
        }
        if (!ResolveCurrentActionDice(actor, target))
        {
            StartNextAction();
            return;
        }
        if (stagePreset == BattleStagePreset::XiaoEgo &&
            xiaoPhase == XiaoBattlePhase::Phase1_XiaoAndMiris &&
            lastDamage > 0)
        {
            BattleUnit& attacker = lastDamageOnActor ? target : actor;
            BattleUnit& victim = lastDamageOnActor ? actor : target;
            if (attacker.character.corePage.id == 1101)
            {
                bool foundBurn = false;
                for (StatusEffect& status : victim.statuses)
                {
                    if (status.type == StatusEffectType::Burn)
                    {
                        ++status.stack;
                        status.duration = (std::max)(status.duration, 2);
                        foundBurn = true;
                        break;
                    }
                }
                if (!foundBurn)
                {
                    victim.statuses.push_back({ StatusEffectType::Burn, 1, 2 });
                }
            }
        }
        if (cinematic.playing)
        {
            cinematic.damageApplied = true;
        }
        if (lastActorRoll > 0 || lastTargetRoll > 0)
        {
            QueueBattleSound(BattleSoundCue::DiceRoll);
        }
        if (lastActorRoll > 0)
        {
            SpawnBattleEffect(BattleEffectType::DiceRoll, actor, 0.24f);
        }
        if (lastTargetRoll > 0)
        {
            SpawnBattleEffect(BattleEffectType::DiceRoll, target, 0.24f);
        }
        hasResolvedActionDice = true;
        hasStartedDiceMotion = false;
        pendingActorMotion = actor.motion;
        pendingTargetMotion = target.motion;
        if (!actor.IsDead())
        {
            actor.motion = BattleUnitMotion::Standing;
        }
        if (!target.IsDead())
        {
            target.motion = BattleUnitMotion::Standing;
        }
        if (cinematic.playing)
        {
            if (!actor.IsDead())
            {
                actor.motion = pendingActorMotion;
            }
            if (!target.IsDead())
            {
                target.motion = pendingTargetMotion;
            }
        }
        if (actor.IsDead())
        {
            actor.deathTimer = -(motionStartTime - diceRollTime);
        }
        if (target.IsDead())
        {
            target.deathTimer = -(motionStartTime - diceRollTime);
        }
        if (lastActorPageName.empty() && lastTargetPageName.empty() && lastActorRoll == 0 && lastTargetRoll == 0)
        {
            clashTimer = motionEndTime;
        }
        return;
    }

    if (hasResolvedActionDice && !hasStartedDiceMotion && clashTimer >= motionStartTime)
    {
        hasStartedDiceMotion = true;
        if (!activeAction.actorPageRuntime.IsAreaAttack())
        {
            FaceUnitToward(actor, target);
            FaceUnitToward(target, actor);
        }
        actor.motion = pendingActorMotion;
        target.motion = pendingTargetMotion;
        if (lastActorRoll > lastTargetRoll)
        {
            QueueUnitMotionSound(actor, lastActorFaceType);
        }
        else if (lastTargetRoll > lastActorRoll)
        {
            QueueUnitMotionSound(target, lastTargetFaceType);
        }
        hitEffectStartTime = clashTimer;
        bool evadeResult =
            actor.motion == BattleUnitMotion::Evade ||
            target.motion == BattleUnitMotion::Evade;
        bool guardResult =
            actor.motion == BattleUnitMotion::Guard ||
            target.motion == BattleUnitMotion::Guard;
        lastHitWasHeavy =
            lastDamage >= 6 ||
            lastActorRoll >= 8 ||
            lastTargetRoll >= 8;
        if (kUseImpactPause && !evadeResult)
        {
            if (lastDamage > 0)
            {
                hitStopRemaining = lastHitWasHeavy ? kHeavyHitStop : kNormalHitStop;
            }
            else if (guardResult)
            {
                hitStopRemaining = kGuardHitStop;
            }
        }

        if (evadeResult)
        {
            SpawnBattleEffect(
                BattleEffectType::Evade,
                actor.motion == BattleUnitMotion::Evade ? actor : target);
        }
        else if (guardResult && lastDamage <= 0)
        {
            BattleUnit& guardingUnit =
                actor.motion == BattleUnitMotion::Guard ? actor : target;
            const bool actorGuarded = &guardingUnit == &actor;
            const std::wstring& guardPageName =
                actorGuarded ? lastActorPageName : lastTargetPageName;
            const int guardDiceIndex =
                actorGuarded ? activeAction.actorDiceCursor : activeAction.targetDiceCursor;
            if (guardingUnit.character.corePage.id == 2001)
            {
                SpawnBattleEffectPreset(
                    guardingUnit,
                    guardingUnit,
                    guardPageName,
                    DiceFaceType::Block,
                    guardDiceIndex);
            }
            else
            {
                SpawnBattleEffect(BattleEffectType::Guard, guardingUnit);
            }
        }
        else if (lastDamage > 0)
        {
            BattleUnit& damagedUnit = lastDamageOnActor ? actor : target;
            const BattleUnit& attacker = lastDamageOnActor ? target : actor;
            const std::wstring& attackPageName =
                lastDamageOnActor ? lastTargetPageName : lastActorPageName;
            DiceFaceType attackFaceType =
                lastDamageOnActor ? lastTargetFaceType : lastActorFaceType;
            SpawnBattleEffectPreset(
                attacker,
                damagedUnit,
                attackPageName,
                attackFaceType,
                lastDamageOnActor
                    ? activeAction.targetDiceCursor
                    : activeAction.actorDiceCursor);
            const std::wstring normalizedAttackPageName =
                ResourceManager::NormalizeBattlePageName(attackPageName);
            if (attacker.character.corePage.id == 2001 &&
                (normalizedAttackPageName == L"랑아공방" ||
                    normalizedAttackPageName == L"크리스탈아틀리에"))
            {
                BattleUnit& movingAttacker = lastDamageOnActor ? target : actor;
                const int side = movingAttacker.position.x < damagedUnit.position.x ? 1 : -1;
                movingAttacker.position.x = damagedUnit.position.x + side * 150;
                movingAttacker.worldX = movingAttacker.position.x;
                movingAttacker.worldY = movingAttacker.position.y;
            }
            SpawnBattleEffect(BattleEffectType::Hit, damagedUnit, lastHitWasHeavy ? 0.42f : 0.3f);
            if (damagedUnit.IsDead())
            {
                QueueBattleSound(BattleSoundCue::Death);
                SpawnBattleEffect(BattleEffectType::Death, damagedUnit, 0.7f);
            }
        }
    }

    if (clashTimer < motionEndTime)
    {
        viewState = hasStartedDiceMotion
            ? BattleViewState::PlayingMotion
            : BattleViewState::ResolvingDice;
        if (!hasStartedDiceMotion)
        {
            return;
        }
        float knockbackTimeRemaining =
            (std::max)(deltaTime, motionEndTime - clashTimer + deltaTime);
        if (actor.motion == BattleUnitMotion::Damaged)
        {
            moveToward(actor.position, actor.targetPosition, knockbackTimeRemaining);
            syncWorld(actor);
        }
        if (target.motion == BattleUnitMotion::Damaged)
        {
            moveToward(target.position, target.targetPosition, knockbackTimeRemaining);
            syncWorld(target);
        }
        if (clashTimer >= motionStartTime && !activeAction.actorPageRuntime.IsAreaAttack())
        {
            FaceUnitToward(actor, target);
            FaceUnitToward(target, actor);
        }
        return;
    }

    SetUnitMotion(actor, BattleUnitMotion::Standing);
    SetUnitMotion(target, BattleUnitMotion::Standing);

    ++currentDiceIndex;
    if (consumeActorDice)
    {
        ++activeAction.actorDiceCursor;
    }
    if (consumeTargetDice)
    {
        ++activeAction.targetDiceCursor;
    }
    if (actor.IsDead() || target.IsDead())
    {
        activeAction.actorDiceCursor = (int)activeAction.actorPageRuntime.dices.size();
        activeAction.targetDiceCursor = (int)activeAction.targetPageRuntime.dices.size();
    }
    else if (actor.IsStaggered())
    {
        activeAction.actorDiceCursor = (int)activeAction.actorPageRuntime.dices.size();
        activeAction.targetDiceCursor = (int)activeAction.targetPageRuntime.dices.size();
    }
    else if (target.IsStaggered())
    {
        activeAction.isClash = false;
        activeAction.targetUsesStoredDefence = false;
        activeAction.targetUsesStoredCounter = false;
        activeAction.targetPageRuntime = BattlePage();
        activeAction.targetDiceCursor = 0;
    }
    consumeActorDice = true;
    consumeTargetDice = true;
    hasResolvedActionDice = false;
    hasStartedDiceMotion = false;
    lastActorRoll = 0;
    lastTargetRoll = 0;

    int targetDiceCount = activeAction.isClash
        ? (int)activeAction.targetPageRuntime.dices.size()
        : 0;
    while (activeAction.actorDiceCursor < (int)activeAction.actorPageRuntime.dices.size() &&
        activeAction.targetDiceCursor >= targetDiceCount)
    {
        const BattleDice& remainingDice =
            activeAction.actorPageRuntime.dices[activeAction.actorDiceCursor];
        if (!remainingDice.IsDefence())
        {
            break;
        }

        actor.storedDefenceDices.push_back(remainingDice);
        if (actor.storedDefencePage.name.empty())
        {
            actor.storedDefencePage = activeAction.actorPageRuntime;
            actor.storedDefencePage.dices.clear();
        }
        actor.storedDefencePage.dices.push_back(remainingDice);
        ++activeAction.actorDiceCursor;
    }

    if (activeAction.actorDiceCursor < (int)activeAction.actorPageRuntime.dices.size())
    {
        if (IsActiveActionXiaoPo())
        {
            cinematic = BattleCinematic();
        }
        if (!activeAction.actorPageRuntime.IsAreaAttack())
        {
            FaceUnitToward(actor, target);
            if (activeAction.isClash)
            {
                FaceUnitToward(target, actor);
            }
        }
        SetApproachTargets(actor, target, false);
        SetUnitMotion(
            actor,
            ShouldMoveActorForActiveAction() ? BattleUnitMotion::Move : BattleUnitMotion::Standing);
        SetUnitMotion(
            target,
            ShouldMoveTargetForActiveAction() ? BattleUnitMotion::Move : BattleUnitMotion::Standing);
        clashTimer = 0.0f;
        return;
    }

    BattleUnit* spentUnit = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    if (spentUnit != nullptr)
    {
        activeAction.actorPageRuntime.consumed = true;
        spentUnit->StoreDefenceDice(activeAction.actorPageRuntime, activeAction.actorDiceCursor);
        SpeedDiceSlot* slot = GetSpeedDiceSlot(*spentUnit, activeAction.actorSlotIndex);
        if (slot != nullptr)
        {
            if (slot->equippedPage.id > 0)
            {
                spentUnit->discardPile.push_back(slot->equippedPage);
            }
            slot->ClearAssignment();
            slot->resolved = true;
        }
    }
    if (activeAction.isClash)
    {
        BattleUnit* spentTarget = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
        if (spentTarget != nullptr)
        {
            if (activeAction.targetUsesStoredCounter)
            {
                spentTarget->storedCounterDices.clear();
                spentTarget->storedCounterPage = BattlePage();
            }
            else if (activeAction.targetUsesStoredDefence)
            {
                int consumedCount = (std::min)(activeAction.targetDiceCursor, (int)spentTarget->storedDefenceDices.size());
                spentTarget->storedDefenceDices.erase(
                    spentTarget->storedDefenceDices.begin(),
                    spentTarget->storedDefenceDices.begin() + consumedCount);
                spentTarget->storedDefencePage.dices = spentTarget->storedDefenceDices;
                if (spentTarget->storedDefenceDices.empty())
                {
                    spentTarget->storedDefencePage = BattlePage();
                }
            }
            else
            {
                spentTarget->StoreDefenceDice(activeAction.targetPageRuntime, activeAction.targetDiceCursor);
                SpeedDiceSlot* targetSlot = GetSpeedDiceSlot(*spentTarget, activeAction.targetSlotIndex);
                if (targetSlot != nullptr && targetSlot->equippedPage.id > 0)
                {
                    spentTarget->discardPile.push_back(targetSlot->equippedPage);
                    targetSlot->ClearAssignment();
                }
                else
                {
                    int spendIndex = activeAction.targetPageIndex;
                    for (int i = 0; i < (int)spentTarget->hand.size(); ++i)
                    {
                        if (spentTarget->hand[i].id == activeAction.targetPageRuntime.id)
                        {
                            spendIndex = i;
                            break;
                        }
                    }
                    spentTarget->SpendPageFromHand(spendIndex);
                }
            }
        }
    }

    StartNextAction();
}

void BattleScene::StartFuriosoCinematic(BattleUnit& actor, BattleUnit& target)
{
    furiosoCinematic = FuriosoCinematic();
    furiosoCinematic.active = true;
    furiosoCinematic.stepStartPosition = actor.position;
    furiosoCinematic.stepEndPosition = actor.position;
    FaceUnitToward(actor, target);
    SetUnitMotion(actor, BattleUnitMotion::Standing);
    SetUnitMotion(target, BattleUnitMotion::Standing);
    viewState = BattleViewState::PlayingMotion;
    battleLog = L"Furioso";
}

bool BattleScene::UpdateFuriosoCinematic(
    DeltaTime deltaTime,
    BattleUnit& actor,
    BattleUnit& target)
{
    if (!furiosoCinematic.active)
    {
        return false;
    }

    constexpr float stepTimes[] =
    {
        0.00f, 0.32f, 0.66f, 1.00f, 1.34f,
        1.68f, 2.02f, 2.36f, 2.70f, 3.04f,
        3.38f, 3.72f, 4.06f, 4.40f, 4.74f,
        5.08f, 5.42f, 5.76f, 6.10f, 6.50f
    };
    constexpr int stepCount = (int)(sizeof(stepTimes) / sizeof(stepTimes[0]));

    furiosoCinematic.timer += deltaTime;
    int stepIndex = 0;
    while (stepIndex + 1 < stepCount &&
        furiosoCinematic.timer >= stepTimes[stepIndex + 1])
    {
        ++stepIndex;
    }
    const int maxStepIndex = (std::min)(stepCount - 1, static_cast<int>(FuriosoStep::End));
    stepIndex = (std::max)(0, (std::min)(stepIndex, maxStepIndex));

    FuriosoStep nextStep = static_cast<FuriosoStep>(stepIndex);

    auto setMotion = [&](BattleUnitMotion motion, DiceFaceType faceType)
        {
            SetUnitMotion(actor, motion);
            QueueUnitMotionSound(actor, faceType);
        };
    auto setPageMotion = [&](
        int pageId,
        int diceIndex,
        DiceFaceType faceType,
        BattleUnitMotion fallbackMotion)
        {
            SkillData* skill = sceneManager->GetGameDataManager()->GetSkill(pageId);
            if (skill == nullptr)
            {
                setMotion(fallbackMotion, faceType);
                return;
            }

            BattlePage page =
                sceneManager->GetGameDataManager()->CreateBattlePage(*skill);
            BattleUnitMotion motion =
                diceIndex >= 0 && diceIndex < (int)page.dices.size()
                ? GetPageDiceMotion(actor, page, diceIndex, page.dices[diceIndex].faceType)
                : fallbackMotion;
            setMotion(motion, faceType);
        };
    auto setPassDestination = [&](int distance)
        {
            const int side = actor.worldX < target.worldX ? 1 : -1;
            const RECT actorBody = GetBodyRect(actor);
            const RECT targetBody = GetBodyRect(target);
            int actorWidth = static_cast<int>(actorBody.right - actorBody.left);
            int actorHalfWidth = (std::max)(1, actorWidth) / 2;
            int targetWidth = static_cast<int>(targetBody.right - targetBody.left);
            int targetHalfWidth = (std::max)(1, targetWidth) / 2;
            int centerDistance = (std::max)(distance, actorHalfWidth + targetHalfWidth + 16);
            furiosoCinematic.stepStartPosition = actor.position;
            furiosoCinematic.stepEndPosition = ClampUnitPositionToBattleBounds(
                actor,
                {
                    target.position.x + side * centerDistance,
                    target.position.y
                },
                GetMotionImage(actor));
        };
    auto spawnStepEffect = [&](const wchar_t* pageName, DiceFaceType faceType, int diceIndex)
        {
            SpawnBattleEffectPreset(actor, target, pageName, faceType, diceIndex);
        };

    constexpr int playedStepCount =
        sizeof(furiosoCinematic.playedStep) / sizeof(furiosoCinematic.playedStep[0]);

    const bool validPlayedStepIndex =
        stepIndex >= 0 && stepIndex < playedStepCount;

    if (nextStep != furiosoCinematic.step ||
        (validPlayedStepIndex && !furiosoCinematic.playedStep[stepIndex]))
    {
        furiosoCinematic.step = nextStep;

        if (validPlayedStepIndex)
        {
            furiosoCinematic.playedStep[stepIndex] = true;
        }
        FaceUnitToward(actor, target);
        furiosoCinematic.stepStartPosition = actor.position;
        furiosoCinematic.stepEndPosition = actor.position;

        switch (nextStep)
        {
        case FuriosoStep::Prepare:
            SetUnitMotion(actor, BattleUnitMotion::Standing);
            break;
        case FuriosoStep::Revolver1:
            setPageMotion(2006, 0, DiceFaceType::Penetrate, BattleUnitMotion::BlackSilenceS1);
            spawnStepEffect(L"로직 아틀리에", DiceFaceType::Penetrate, 0);
            break;
        case FuriosoStep::Revolver2:
            setPageMotion(2006, 1, DiceFaceType::Penetrate, BattleUnitMotion::BlackSilenceS2);
            spawnStepEffect(L"로직 아틀리에", DiceFaceType::Penetrate, 1);
            break;
        case FuriosoStep::Penetrate:
            setPassDestination(95);
            setPageMotion(2004, 0, DiceFaceType::Penetrate, BattleUnitMotion::Penetrate);
            spawnStepEffect(L"알라스 공방", DiceFaceType::Penetrate, 0);
            break;
        case FuriosoStep::HitBack:
            setPageMotion(2003, 1, DiceFaceType::Hit, BattleUnitMotion::Hit);
            spawnStepEffect(L"늙은소년 공방", DiceFaceType::Hit, 1);
            break;
        case FuriosoStep::Lance:
            setPageMotion(2005, 0, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS3);
            spawnStepEffect(L"묵 공방", DiceFaceType::Slash, 0);
            break;
        case FuriosoStep::Sword:
            setMotion(BattleUnitMotion::BlackSilenceS4, DiceFaceType::Slash);
            spawnStepEffect(L"묵 공방", DiceFaceType::Slash, 0);
            break;
        case FuriosoStep::Gauntlet1:
            setPassDestination(95);
            setPageMotion(2002, 0, DiceFaceType::Penetrate, BattleUnitMotion::BlackSilenceS5);
            spawnStepEffect(L"랑아 공방", DiceFaceType::Penetrate, 0);
            break;
        case FuriosoStep::Gauntlet2:
            setPassDestination(95);
            setPageMotion(2002, 1, DiceFaceType::Penetrate, BattleUnitMotion::BlackSilenceS6);
            spawnStepEffect(L"랑아 공방", DiceFaceType::Penetrate, 1);
            break;
        case FuriosoStep::Dagger:
            setPassDestination(95);
            setPageMotion(2002, 2, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS7);
            spawnStepEffect(L"랑아 공방", DiceFaceType::Slash, 2);
            break;
        case FuriosoStep::Axe:
            setPageMotion(2001, 0, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS8);
            spawnStepEffect(L"느티나무 공방", DiceFaceType::Slash, 0);
            break;
        case FuriosoStep::Mace:
            setPageMotion(2001, 1, DiceFaceType::Hit, BattleUnitMotion::BlackSilenceS9);
            spawnStepEffect(L"느티나무 공방", DiceFaceType::Hit, 1);
            break;
        case FuriosoStep::GreatSword:
            setPageMotion(2009, 0, DiceFaceType::Hit, BattleUnitMotion::BlackSilenceS10);
            spawnStepEffect(L"휠스 인더스트리", DiceFaceType::Hit, 0);
            hitStopRemaining = 0.08f;
            break;
        case FuriosoStep::Delay:
            SetUnitMotion(actor, BattleUnitMotion::Standing);
            break;
        case FuriosoStep::DualWield:
            setPassDestination(95);
            setPageMotion(2008, 1, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS15);
            spawnStepEffect(L"크리스탈 아틀리에", DiceFaceType::Slash, 1);
            break;
        case FuriosoStep::Shotgun:
            setPageMotion(2006, 2, DiceFaceType::Hit, BattleUnitMotion::BlackSilenceS11);
            spawnStepEffect(L"로직 아틀리에", DiceFaceType::Penetrate, 2);
            hitStopRemaining = 0.08f;
            break;
        case FuriosoStep::Durandal1:
            setPageMotion(2007, 0, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS12);
            spawnStepEffect(L"뒤랑달", DiceFaceType::Slash, 0);
            break;
        case FuriosoStep::DurandalDash:
            setPassDestination(95);
            setPageMotion(2007, 1, DiceFaceType::Slash, BattleUnitMotion::BlackSilenceS13);
            spawnStepEffect(L"뒤랑달", DiceFaceType::Slash, 1);
            break;
        case FuriosoStep::DurandalStrong:
            setMotion(BattleUnitMotion::BlackSilenceS14, DiceFaceType::Slash);
            if (!furiosoCinematic.damageApplied)
            {
                furiosoCinematic.damageApplied = true;
                FaceUnitToward(actor, target);
                if (ResolveCurrentActionDice(actor, target))
                {
                    if (lastDamage > 0)
                    {
                        lastHitWasHeavy = true;
                        hitEffectStartTime = clashTimer;
                        SpawnBattleEffectPreset(
                            actor,
                            target,
                            L"뒤랑달",
                            DiceFaceType::Slash,
                            1);
                        SpawnBattleEffect(BattleEffectType::Hit, target, 0.45f);
                        hitStopRemaining = 0.14f;
                    }
                }
            }
            break;
        case FuriosoStep::End:
            FinishFuriosoCinematic(actor, target);
            return true;
        }
    }

    int currentIndex = (int)furiosoCinematic.step;
    if (currentIndex < 0) currentIndex = 0;
    if (currentIndex >= stepCount) currentIndex = stepCount - 1;
    int nextIndex = currentIndex + 1;
    if (nextIndex >= stepCount) nextIndex = stepCount - 1;
    const float stepDuration =
        (std::max)(0.01f, stepTimes[nextIndex] - stepTimes[currentIndex]);
    const float stepProgress = (std::clamp)(
        (furiosoCinematic.timer - stepTimes[currentIndex]) / stepDuration,
        0.0f,
        1.0f);
    if (furiosoCinematic.stepStartPosition.x != furiosoCinematic.stepEndPosition.x ||
        furiosoCinematic.stepStartPosition.y != furiosoCinematic.stepEndPosition.y)
    {
        actor.position.x = (int)std::lround(
            furiosoCinematic.stepStartPosition.x +
            (furiosoCinematic.stepEndPosition.x - furiosoCinematic.stepStartPosition.x) *
            stepProgress);
        actor.position.y = (int)std::lround(
            furiosoCinematic.stepStartPosition.y +
            (furiosoCinematic.stepEndPosition.y - furiosoCinematic.stepStartPosition.y) *
            stepProgress);
        actor.worldX = actor.position.x;
        actor.worldY = actor.position.y;
    }

    target.motion = furiosoCinematic.step == FuriosoStep::Prepare ||
        furiosoCinematic.step == FuriosoStep::Delay
        ? BattleUnitMotion::Standing
        : BattleUnitMotion::Damaged;
    viewState = BattleViewState::PlayingMotion;
    return true;
}

void BattleScene::FinishFuriosoCinematic(BattleUnit& actor, BattleUnit& target)
{
    const Vec2 returnStart = actor.position;
    actor.homePosition = ClampUnitPositionToBattleBounds(
        actor,
        actor.homePosition,
        GetMotionImage(actor));
    actor.position = actor.homePosition;
    actor.worldX = actor.position.x;
    actor.worldY = actor.position.y;
    RestoreDefaultFacing(actor);
    SetUnitMotion(actor, BattleUnitMotion::Standing);
    if (!target.IsDead())
    {
        SetUnitMotion(target, target.IsStaggered()
            ? BattleUnitMotion::Damaged
            : BattleUnitMotion::Standing);
    }

    constexpr int returnEffects = 4;
    for (int i = 0; i < returnEffects; ++i)
    {
        const float t = i / (float)(returnEffects - 1);
        Vec2 position
        {
            (int)std::lround(returnStart.x + (actor.homePosition.x - returnStart.x) * t),
            (int)std::lround(returnStart.y + (actor.homePosition.y - returnStart.y) * t)
        };
        SpawnBattleEffect(BattleEffectType::ReturnHome, position, 0.28f);
        battleEffects.back().startDelay = i * 0.04f;
    }

    SpeedDiceSlot* actorSlot = GetSpeedDiceSlot(actor, activeAction.actorSlotIndex);
    activeAction.actorPageRuntime.consumed = true;
    if (actorSlot != nullptr)
    {
        if (actorSlot->equippedPage.id > 0)
        {
            actor.discardPile.push_back(actorSlot->equippedPage);
        }
        actorSlot->ClearAssignment();
        actorSlot->resolved = true;
    }
    if (activeAction.isClash)
    {
        if (activeAction.targetUsesStoredCounter)
        {
            target.storedCounterDices.clear();
            target.storedCounterPage = BattlePage();
        }
        else if (activeAction.targetUsesStoredDefence)
        {
            const int consumedCount = (std::min)(
                activeAction.targetDiceCursor,
                (int)target.storedDefenceDices.size());
            target.storedDefenceDices.erase(
                target.storedDefenceDices.begin(),
                target.storedDefenceDices.begin() + consumedCount);
            target.storedDefencePage.dices = target.storedDefenceDices;
            if (target.storedDefenceDices.empty())
            {
                target.storedDefencePage = BattlePage();
            }
        }
        else
        {
            target.StoreDefenceDice(
                activeAction.targetPageRuntime,
                activeAction.targetDiceCursor);
            SpeedDiceSlot* targetSlot =
                GetSpeedDiceSlot(target, activeAction.targetSlotIndex);
            if (targetSlot != nullptr && targetSlot->equippedPage.id > 0)
            {
                target.discardPile.push_back(targetSlot->equippedPage);
                targetSlot->ClearAssignment();
                targetSlot->resolved = true;
            }
        }
    }

    furiosoCinematic = FuriosoCinematic();
    activeActionValid = false;
    StartNextAction();
}

void BattleScene::UpdateBattleEffects(DeltaTime deltaTime)
{
    for (BattleEffectEvent& effect : battleEffects)
    {
        effect.elapsed += deltaTime;
    }
    battleEffects.erase(
        std::remove_if(
            battleEffects.begin(),
            battleEffects.end(),
            [](const BattleEffectEvent& effect)
            {
                return effect.elapsed >= effect.startDelay + effect.duration;
            }),
        battleEffects.end());
}

void BattleScene::SpawnBattleEffect(BattleEffectType type, const BattleUnit& unit, float duration)
{
    BattleEffectEvent effect;
    effect.type = type;
    effect.position = unit.position;
    effect.position.y -= unit.bodyMetric.height / 2;
    effect.duration = (std::max)(0.01f, duration);
    effect.mirrored = unit.character.team == Team::Enemy;
    battleEffects.push_back(effect);
}

void BattleScene::SpawnBattleEffect(BattleEffectType type, const Vec2& position, float duration)
{
    BattleEffectEvent effect;
    effect.type = type;
    effect.position = position;
    effect.duration = (std::max)(0.01f, duration);
    if (type == BattleEffectType::ReturnHome)
    {
        effect.imagePath = L"test\\return_home_sheet.png";
        effect.frameColumns = 4;
        effect.frameRows = 4;
        effect.totalFrames = 16;
        effect.frameWidth = 256;
        effect.frameHeight = 256;
    }
    battleEffects.push_back(effect);
}

const BattleEffectPreset* BattleScene::FindBattleEffectPreset(
    const std::wstring& pageName,
    DiceFaceType faceType,
    int diceIndex) const
{
    struct NamedPreset
    {
        const wchar_t* pageName;
        BattleEffectPreset preset;
    };

    static const BattleEffectPreset blackSilenceGuard =
        { L"test\\검은침묵_가드.png", 0.38f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset gauntlet1 =
        { L"test\\검은침묵_건틀릿1.png", 0.38f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset gauntlet2 =
        { L"test\\검은침묵_건틀릿2.png", 0.38f, 1.0f, 0, 0, true, true };
    static const BattleEffectPreset axe =
        { L"test\\검은침묵_도끼.png", 0.38f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset mace =
        { L"test\\검은침묵_메이스.png", 0.38f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset lance =
        { L"test\\검은침묵_랜스.png", 0.38f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset revolver =
        { L"test\\검은침묵_리볼버.png", 0.36f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset shotgun =
        { L"test\\검은침묵_샷건.png", 0.40f, 1.0f, 0, 0, true, false };
    static const BattleEffectPreset dualSword =
        { L"test\\검은침묵_쌍검.png", 0.38f, 1.0f, 0, 0, true, true };

    const std::wstring normalizedName = ResourceManager::NormalizeBattlePageName(pageName);
    if (faceType == DiceFaceType::Block)
    {
        return &blackSilenceGuard;
    }
    if (normalizedName == L"랑아공방")
    {
        return diceIndex == 1 ? &gauntlet2 : &gauntlet1;
    }
    if (normalizedName == L"느티나무공방")
    {
        return diceIndex == 0 ? &axe : &mace;
    }
    if (normalizedName == L"알라스공방")
    {
        return &lance;
    }
    if (normalizedName == L"로직아틀리에")
    {
        return diceIndex == 2 ? &shotgun : &revolver;
    }
    if (normalizedName == L"늙은소년공방")
    {
        return diceIndex == 0 ? &blackSilenceGuard : &mace;
    }
    if (normalizedName == L"크리스탈아틀리에" && (diceIndex == 2 || diceIndex == 3))
    {
        return &dualSword;
    }

    // Custom static presets for Riu (Xiao & Miris)
    static const BattleEffectPreset specUpyeo = { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true };
    static const BattleEffectPreset specHoing = { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true };
    static const BattleEffectPreset spec1Gyeo = { L"Asset\\특수-1-궤적.png", 0.42f, 1.0f, 0, -10, true, true };
    static const BattleEffectPreset hoing4 = { L"Asset\\횡_4.png", 0.42f, 1.0f, 0, -10, true, true };
    static const BattleEffectPreset hoing9 = { L"Asset\\횡_9.png", 0.48f, 1.0f, 0, -15, true, true };
    static const BattleEffectPreset spec2Yong = { L"Asset\\특수-2-용.png", 0.5f, 1.0f, 0, -10, true, true };
    static const BattleEffectPreset yeomlyongHit = { L"Asset\\염룡권_타격.png", 0.45f, 1.0f, 0, -10, true, false }; // miris hand position (attached to attacker)
    static const BattleEffectPreset yeomlyongDmg = { L"Asset\\염룡권_피격.png", 0.45f, 1.0f, 0, -10, true, true }; // reverse-mirror (attached to target)
    static const BattleEffectPreset hoing5 = { L"Asset\\횡_5.png", 0.42f, 1.0f, 0, -10, true, true };
    static const BattleEffectPreset xiaoDmg = { L"Asset\\리우1_샤오피격.png", 0.45f, 1.0f, 0, -10, true, true }; // reverse-mirror (attached to target)

    // Check if the current combatant uses Xiao/Miris/XiaoEgo core pages
    // Since attacker/target are not parameters of FindBattleEffectPreset, we check the page names directly or handle them via mapping.
    if (normalizedName == L"휘몰아치기-애")
    {
        return diceIndex == 0 ? &specUpyeo : &specHoing;
    }
    if (normalizedName == L"이문")
    {
        if (diceIndex == 0) return &spec1Gyeo;
    }
    if (normalizedName == L"금예")
    {
        return &spec2Yong;
    }
    if (normalizedName == L"염룡권")
    {
        if (diceIndex == 1) // second hit (Hit type)
        {
            // We can return the Hit preset. If the caller needs both hit/damaged effects, we'll spawn the damage effect during trigger or decide based on the return.
            // But FindBattleEffectPreset only returns one preset. Let's return the hit preset, and we can handle spawning target effect inside SpawnBattleEffectPreset or map them.
            // Wait, "염룡권_타격: 염룡권 2번째 주사위 사용시 미리스 손위치 (attacker)", "염룡권_피격: 피격대상 (target)".
            // Let's return a special composite or check if we can handle this inside SpawnBattleEffectPreset.
            // To do this, let's let FindBattleEffectPreset return a special preset or make SpawnBattleEffectPreset handle them directly.
        }
    }

    static const NamedPreset pagePresets[] =
    {
        { L"화룡참", { L"Asset\\리우1_샤오_특수올려베기.png", 0.42f, 1.0f, 0, -20, true, true } },
        { L"불꽃의 윤무", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"타오르는 감정", { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true } },
        { L"휘몰아치기-애", { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true } },
        { L"포뢰", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"애자", { L"Asset\\리우1_샤오_특수올려베기.png", 0.46f, 1.0f, 0, -20, true, true } },
        { L"도철", { L"Asset\\특수-횡베기.png", 0.48f, 1.1f, 0, -15, true, true } },
        { L"역린", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"초도", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"비희", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"금예", { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true } },
        { L"이문", { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true } },
        { L"염룡권", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"전면전", { L"Asset\\특수-횡베기.png", 0.42f, 1.0f, 0, -10, true, true } },
        { L"격렬한 불꽃", { L"Asset\\특수-올려베기.png", 0.46f, 1.0f, 0, -20, true, true } }
    };

    for (const NamedPreset& mapping : pagePresets)
    {
        if (pageName == mapping.pageName)
        {
            return &mapping.preset;
        }
    }

    static const BattleEffectPreset slashPreset =
        { L"Asset\\뒷골목의 참격.png", 0.34f, 1.0f, 0, 0, true, true };
    static const BattleEffectPreset hitPreset =
        { L"Asset\\뒷골목의 타격.png", 0.34f, 1.0f, 0, 0, true, true };
    static const BattleEffectPreset penetratePreset =
        { L"Asset\\뒷골목의 관통.png", 0.34f, 1.0f, 0, 0, true, true };

    switch (faceType)
    {
    case DiceFaceType::Slash: return &slashPreset;
    case DiceFaceType::Hit: return &hitPreset;
    case DiceFaceType::Penetrate: return &penetratePreset;
    default: return nullptr;
    }
}

void BattleScene::SpawnBattleEffectPreset(
    const BattleUnit& attacker,
    const BattleUnit& target,
    const std::wstring& pageName,
    DiceFaceType faceType,
    int diceIndex)
{
    const std::wstring normalizedName = ResourceManager::NormalizeBattlePageName(pageName);
    int corePageId = attacker.character.corePage.id;
    bool isRiuAttacker =
        corePageId == 1101 || corePageId == 1102 || corePageId == 1103 ||
        corePageId == 2101 || corePageId == 2102 || corePageId == 2103;

    // Custom interception for Riu attacks
    if (isRiuAttacker)
    {
        if (normalizedName == L"염룡권" && diceIndex == 1)
        {
            // Spawn Yeomlyong Hit at attacker
            RECT attRect = GetBodyRect(attacker);
            BattleEffectEvent attEffect;
            attEffect.type = BattleEffectType::Hit;
            attEffect.position.x = (attRect.left + attRect.right) / 2;
            attEffect.position.y = (attRect.top + attRect.bottom) / 2 - 10;
            attEffect.duration = 0.45f;
            attEffect.scale = 1.0f;
            attEffect.path = L"Asset\\염룡권_타격.png";
            attEffect.mirrored = (target.worldX > attacker.worldX);
            battleEffects.push_back(attEffect);

            // Spawn Yeomlyong Dmg at target with reverse-mirroring
            RECT trgRect = GetBodyRect(target);
            BattleEffectEvent trgEffect;
            trgEffect.type = BattleEffectType::Hit;
            trgEffect.position.x = (trgRect.left + trgRect.right) / 2;
            trgEffect.position.y = (trgRect.top + trgRect.bottom) / 2 - 10;
            trgEffect.duration = 0.45f;
            trgEffect.scale = 1.0f;
            trgEffect.path = L"Asset\\염룡권_피격.png";
            trgEffect.mirrored = !(target.worldX > attacker.worldX); // Reverse mirror
            battleEffects.push_back(trgEffect);
            return;
        }

        // Spawn target damage effect (리우1_샤오피격.png) instead of or in addition to slash/hit/penetrate presets.
        // According to user request: "리우1_샤오피격 : 샤오의 공격에 피격당한 캐릭터에게 피격이펙트로 나타남. 기존 이펙트와 반대로 좌우반전 필요"
        // Let's spawn the target damage effect alongside the attack slice effect, or let it override.
        // Spawning both is usually best for playability, or replacing standard hit. Let's spawn it at the target.
        RECT trgRect = GetBodyRect(target);
        BattleEffectEvent dmgEffect;
        dmgEffect.type = BattleEffectType::Hit;
        dmgEffect.position.x = (trgRect.left + trgRect.right) / 2;
        dmgEffect.position.y = (trgRect.top + trgRect.bottom) / 2 - 10;
        dmgEffect.duration = 0.45f;
        dmgEffect.scale = 1.0f;
        dmgEffect.path = L"Asset\\리우1_샤오피격.png";
        dmgEffect.mirrored = !(target.worldX > attacker.worldX); // Reverse mirror
        battleEffects.push_back(dmgEffect);
    }

    const BattleEffectPreset* preset = FindBattleEffectPreset(pageName, faceType, diceIndex);
    if (preset == nullptr || preset->path.empty())
    {
        return;
    }

    // Apply Riu specific overrides to standard presets if attacker is Riu
    std::wstring presetPath = preset->path;
    if (attacker.character.team == Team::Enemy &&
        (corePageId == 1101 || corePageId == 1103) &&
        faceType == DiceFaceType::Slash)
    {
        presetPath = L"Asset\\횡_9.png";
    }
    if (isRiuAttacker)
    {
        if (presetPath == L"Asset\\뒷골목의 참격.png")
        {
            presetPath = (corePageId == 1102) ? L"Asset\\횡_4.png" : L"Asset\\횡_9.png";
        }
        else if (presetPath == L"Asset\\뒷골목의 관통.png")
        {
            presetPath = L"Asset\\횡_5.png";
        }
    }

    const BattleUnit& anchorUnit = preset->attachToTarget ? target : attacker;
    RECT bodyRect = GetBodyRect(anchorUnit);
    BattleEffectEvent effect;
    effect.type = BattleEffectType::Hit;
    effect.position.x = (bodyRect.left + bodyRect.right) / 2 + preset->offsetX;
    effect.position.y = (bodyRect.top + bodyRect.bottom) / 2 + preset->offsetY;
    effect.duration = (std::max)(0.01f, preset->duration);
    effect.scale = (std::max)(0.01f, preset->scale);
    effect.path = presetPath;
    const bool attackDirectionRight = target.worldX > attacker.worldX;
    bool shouldMirror = attackDirectionRight;
    if (presetPath.find(L"검은침묵_건틀릿") != std::wstring::npos ||
        presetPath.find(L"랑아공방") != std::wstring::npos ||
        normalizedName == L"랑아공방")
    {
        shouldMirror = false;
    }
    // Reverse mirroring rule for specific target assets
    if (presetPath == L"Asset\\염룡권_피격.png" || presetPath == L"Asset\\리우1_샤오피격.png")
    {
        shouldMirror = !attackDirectionRight;
    }
    effect.mirrored =
        preset->flipByAttackerDirection && shouldMirror;
    std::wstring effectLog =
        L"[EffectFlip] effect=" + presetPath +
        L" attackRight=" + std::to_wstring(attackDirectionRight ? 1 : 0) +
        L" flip=" + std::to_wstring(effect.mirrored ? 1 : 0) +
        L"\n";
    OutputDebugStringW(effectLog.c_str());
    battleEffects.push_back(effect);
}

void BattleScene::QueueBattleSound(BattleSoundCue cue)
{
    SoundManager* soundManager = sceneManager->GetSoundManager();
    if (soundManager == nullptr)
    {
        return;
    }

    const wchar_t* path = GetBattleSoundAssetPath(cue);
    if (cue == BattleSoundCue::BattleBgm)
    {
        soundManager->PlayBgm(path);
        return;
    }
    soundManager->Play(path);
}

void BattleScene::QueueUnitMotionSound(const BattleUnit& unit, DiceFaceType faceType)
{
    SoundManager* soundManager = sceneManager->GetSoundManager();
    if (soundManager != nullptr)
    {
        const BattlePage* page = nullptr;
        int diceIndex = 0;
        if (activeActionValid)
        {
            const std::vector<BattleUnit>& actorUnits =
                activeAction.actorIsAlly ? allies : enemies;
            const bool isActor =
                activeAction.actorIndex >= 0 &&
                activeAction.actorIndex < (int)actorUnits.size() &&
                &unit == &actorUnits[activeAction.actorIndex];
            page = isActor
                ? &activeAction.actorPageRuntime
                : &activeAction.targetPageRuntime;
            diceIndex = isActor
                ? activeAction.actorDiceCursor
                : activeAction.targetDiceCursor;
        }
        if (page != nullptr && page->id == 3009)
        {
            soundManager->Play(diceIndex == 0
                ? L"Asset\\Audio\\Riu_Shao_UpperAtk.ogg"
                : L"Asset\\Audio\\Xiao_Stong_Hori.ogg");
            return;
        }
        if (page != nullptr && page->id == 3011)
        {
            soundManager->Play(L"Asset\\Audio\\Xiao_DragonUp_Start.ogg");
            return;
        }
        if (page != nullptr && page->id == 3015)
        {
            soundManager->Play(diceIndex == 0
                ? L"Asset\\Audio\\Xiao_LandHit_Charge.ogg"
                : L"Asset\\Audio\\Xiao_LandHit_Hit.ogg");
            return;
        }
        soundManager->Play(GetUnitMotionSoundAssetPath(unit, faceType));
    }
}

void BattleScene::UpdateBattleBgm()
{
    int emotionLevel = GetBattleEmotionLevel();
    int bgmTier = 1;
    const wchar_t* bgmPath = L"Asset\\Audio\\BGM\\케테르_구간1.ogg";
    if (emotionLevel >= 5)
    {
        bgmTier = 3;
        bgmPath = L"Asset\\Audio\\BGM\\케테르_구간3.ogg";
    }
    else if (emotionLevel >= 3)
    {
        bgmTier = 2;
        bgmPath = L"Asset\\Audio\\BGM\\케테르_구간2.ogg";
    }

    if (currentBattleBgmTier == bgmTier)
    {
        return;
    }
    currentBattleBgmTier = bgmTier;

    SoundManager* soundManager = sceneManager->GetSoundManager();
    if (soundManager != nullptr)
    {
        soundManager->PlayBgm(bgmPath);
    }
}

int BattleScene::GetBattleEmotionLevel() const
{
    int emotionLevel = 0;
    for (const BattleUnit& ally : allies)
    {
        emotionLevel = (std::max)(emotionLevel, ally.emotionLevel);
    }
    return emotionLevel;
}

const wchar_t* BattleScene::GetBattleSoundAssetPath(BattleSoundCue cue) const
{
    switch (cue)
    {
    case BattleSoundCue::BattleBgm: return L"Asset\\Audio\\BGM\\케테르_구간1.ogg";
    case BattleSoundCue::CardApply: return L"Asset\\Audio\\Card_Apply.ogg";
    case BattleSoundCue::CardSelect: return L"Asset\\Audio\\Card_Select.ogg";
    case BattleSoundCue::CardCancel: return L"Asset\\Audio\\Card_Cancel.ogg";
    case BattleSoundCue::CardOver: return L"Asset\\Audio\\Card_Over.ogg";
    case BattleSoundCue::TurnEnd: return L"Asset\\Audio\\Battle_TurnEnd.ogg";
    case BattleSoundCue::RoundStart: return L"Asset\\Audio\\RoundStart.ogg";
    case BattleSoundCue::DiceClick: return L"Asset\\Audio\\Dice_Click.ogg";
    case BattleSoundCue::DiceRoll: return L"Asset\\Audio\\Dice_Roll.ogg";
    case BattleSoundCue::Death: return L"Asset\\Audio\\Battle_Dead.ogg";
    default: return L"";
    }
}

const wchar_t* BattleScene::GetUnitMotionSoundAssetPath(
    const BattleUnit& unit,
    DiceFaceType faceType) const
{
    BattleUnitMotion motion = unit.motion;
    int corePageId = unit.character.corePage.id;

    if (corePageId == 2001)
    {
        switch (motion)
        {
        case BattleUnitMotion::BlackSilenceS1:
        case BattleUnitMotion::BlackSilenceS2:
            return L"Asset\\Audio\\Roland\\Roland_Revolver.ogg";
        case BattleUnitMotion::BlackSilenceS3:
            return L"Asset\\Audio\\Roland\\Roland_LongSword_Atk.ogg";
        case BattleUnitMotion::BlackSilenceS4:
            return L"Asset\\Audio\\Roland\\Roland_LongSword_Fin.ogg";
        case BattleUnitMotion::BlackSilenceS5:
        case BattleUnitMotion::BlackSilenceS6:
            return L"Asset\\Audio\\Roland\\Roland_DuelSword_Strong.ogg";
        case BattleUnitMotion::BlackSilenceS7:
            return L"Asset\\Audio\\Roland\\Roland_ShortSword.ogg";
        case BattleUnitMotion::BlackSilenceS8:
            return L"Asset\\Audio\\Roland\\Roland_Axe.ogg";
        case BattleUnitMotion::BlackSilenceS9:
            return L"Asset\\Audio\\Roland\\Roland_Mace.ogg";
        case BattleUnitMotion::BlackSilenceS10:
            return L"Asset\\Audio\\Roland\\Roland_GreatSword.ogg";
        case BattleUnitMotion::BlackSilenceS11:
            return L"Asset\\Audio\\Roland\\Roland_Shotgun.ogg";
        case BattleUnitMotion::BlackSilenceS12:
            return L"Asset\\Audio\\Roland\\Roland_Duralandal_Down.ogg";
        case BattleUnitMotion::BlackSilenceS13:
            return L"Asset\\Audio\\Roland\\Roland_Duralandal_Up.ogg";
        case BattleUnitMotion::BlackSilenceS14:
            return L"Asset\\Audio\\Roland\\Roland_Duralandal_Stong.ogg";
        case BattleUnitMotion::BlackSilenceS15:
        case BattleUnitMotion::Slash:
            return L"Asset\\Audio\\Roland\\Roland_DuelSword.ogg";
        case BattleUnitMotion::Guard:
            return L"Asset\\Audio\\Roland\\Roland_Guard.ogg";
        case BattleUnitMotion::Evade:
            return L"Asset\\Audio\\Roland\\Roland_Evasion.ogg";
        default:
            break;
        }
    }

    if (motion == BattleUnitMotion::Guard)
    {
        return corePageId == 1101 || corePageId == 1102 || corePageId == 1103
            ? L"Asset\\Audio\\Riu_Guard.ogg"
            : L"Asset\\Audio\\Defense_Guard.ogg";
    }
    if (motion == BattleUnitMotion::Evade)
    {
        return L"Asset\\Audio\\Defense_Evasion.ogg";
    }

    bool usesXiaoSounds =
        corePageId == 1101 || corePageId == 1102 || corePageId == 1103 ||
        corePageId == 2101 || corePageId == 2102 || corePageId == 2103;
    bool usesMassSounds =
        corePageId == 1001 || corePageId == 1002 || corePageId == 1003;
    switch (faceType)
    {
    case DiceFaceType::Slash:
        return usesXiaoSounds
            ? L"Asset\\Audio\\Xiao_Hori.ogg"
            : usesMassSounds
                ? L"Asset\\Audio\\Mass_Hori.ogg"
                : L"Asset\\Audio\\Sword_Hori.ogg";
    case DiceFaceType::Penetrate:
        return usesXiaoSounds
            ? L"Asset\\Audio\\Xiao_Stab.ogg"
            : usesMassSounds
                ? L"Asset\\Audio\\Mass_Stab.ogg"
                : L"Asset\\Audio\\Sword_Stab.ogg";
    case DiceFaceType::Hit:
        return usesXiaoSounds
            ? L"Asset\\Audio\\Xiao_Vert.ogg"
            : usesMassSounds
                ? L"Asset\\Audio\\Mass_Vert.ogg"
                : L"Asset\\Audio\\Sword_Vert.ogg";
    default:
        return L"";
    }
}

const wchar_t* BattleScene::GetBattleEffectAssetPath(BattleEffectType type) const
{
    switch (type)
    {
    case BattleEffectType::ReturnHome: return L"test\\return_home_sheet.png";
    default: return L"";
    }
}

void BattleScene::FaceUnitToward(BattleUnit& actor, const BattleUnit& target)
{
    const bool targetIsRight = target.worldX > actor.worldX;
    actor.flipHorizontal = targetIsRight;

    std::wstring facingLog =
        L"[Facing] page=" + activeAction.actorPageRuntime.name +
        L" dice=" + std::to_wstring(activeAction.actorDiceCursor) +
        L" actorX=" + std::to_wstring(actor.worldX) +
        L" targetX=" + std::to_wstring(target.worldX) +
        L" targetRight=" + std::to_wstring(targetIsRight ? 1 : 0) +
        L" flip=" + std::to_wstring(actor.flipHorizontal ? 1 : 0) +
        L"\n";
    OutputDebugStringW(facingLog.c_str());
}

void BattleScene::RestoreDefaultFacing(BattleUnit& unit)
{
    unit.flipHorizontal = unit.character.team == Team::Enemy;
}

void BattleScene::SetApproachTargets(BattleUnit& actor, BattleUnit& target, bool moveTargetForClash)
{
    int actorSide = actor.position.x < target.position.x ? -1 : 1;
    RECT actorBodyRect = GetBodyRect(actor);
    RECT targetBodyRect = GetBodyRect(target);
    int actorBodyWidth = actorBodyRect.right - actorBodyRect.left;
    int targetBodyWidth = targetBodyRect.right - targetBodyRect.left;
    int centerDistance = actorBodyWidth / 2 + targetBodyWidth / 2 + GetApproachGapForCurrentDice(actor);
    int halfDistance = centerDistance / 2;
    int centerX = (actor.position.x + target.position.x) / 2;
    int centerY = (actor.position.y + target.position.y) / 2;

    bool actorRanged = activeAction.actorPageRuntime.IsRanged();
    bool targetRanged = activeAction.isClash && activeAction.targetPageRuntime.IsRanged();

    actor.targetPosition = actor.position;
    target.targetPosition = target.position;
    auto clampTargets = [&]()
        {
            actor.targetPosition = ClampUnitPositionToBattleBounds(
                actor,
                actor.targetPosition,
                GetMotionImage(actor));
            target.targetPosition = ClampUnitPositionToBattleBounds(
                target,
                target.targetPosition,
                GetMotionImage(target));
        };

    if (activeAction.actorPageRuntime.IsAreaAttack())
    {
        clampTargets();
        return;
    }

    if (activeAction.isClash && actorRanged)
    {
        clampTargets();
        return;
    }

    if (activeAction.isClash && !actorRanged && targetRanged)
    {
        if (activeAction.targetDiceCursor < (int)activeAction.targetPageRuntime.dices.size())
        {
            clampTargets();
            return;
        }
        actor.targetPosition =
        {
            target.position.x + actorSide * centerDistance,
            target.position.y
        };
        clampTargets();
        return;
    }

    if (activeAction.isClash && !actorRanged && !targetRanged && moveTargetForClash)
    {
        actor.targetPosition = { centerX + actorSide * halfDistance, centerY };
        target.targetPosition = { centerX - actorSide * halfDistance, centerY };
        clampTargets();
        return;
    }

    if (!actorRanged)
    {
        actor.targetPosition =
        {
            target.position.x + actorSide * centerDistance,
            target.position.y
        };
    }

    clampTargets();
}

bool BattleScene::ShouldMoveActorForActiveAction() const
{
    if (activeAction.actorPageRuntime.IsRanged() ||
        activeAction.actorPageRuntime.IsAreaAttack())
    {
        return false;
    }
    if (activeAction.isClash &&
        activeAction.targetPageRuntime.IsRanged() &&
        activeAction.targetDiceCursor < (int)activeAction.targetPageRuntime.dices.size())
    {
        return false;
    }
    return true;
}

bool BattleScene::ShouldMoveTargetForActiveAction() const
{
    if (!activeAction.isClash ||
        activeAction.actorPageRuntime.IsRanged() ||
        activeAction.targetPageRuntime.IsRanged() ||
        activeAction.actorPageRuntime.IsAreaAttack() ||
        activeAction.targetPageRuntime.IsAreaAttack())
    {
        return false;
    }
    return true;
}

int BattleScene::GetApproachGapForCurrentDice(const BattleUnit& actor) const
{
    constexpr int defaultGap = 110;
    if (!activeActionValid || actor.character.corePage.id != 2001 ||
        activeAction.actorPageRuntime.dices.empty())
    {
        return defaultGap;
    }

    int diceIndex = (std::min)(activeAction.actorDiceCursor,
        (int)activeAction.actorPageRuntime.dices.size() - 1);
    const BattleDice& dice = activeAction.actorPageRuntime.dices[diceIndex];
    BattleUnitMotion motion = GetPageDiceMotion(
        actor,
        activeAction.actorPageRuntime,
        diceIndex,
        dice.faceType);

    switch (motion)
    {
    case BattleUnitMotion::BlackSilenceS1:
    case BattleUnitMotion::BlackSilenceS2:
        return 280;
    case BattleUnitMotion::BlackSilenceS3:
    case BattleUnitMotion::BlackSilenceS4:
        return 215;
    case BattleUnitMotion::BlackSilenceS5:
    case BattleUnitMotion::BlackSilenceS6:
    case BattleUnitMotion::BlackSilenceS7:
        return 80;
    case BattleUnitMotion::BlackSilenceS8:
    case BattleUnitMotion::BlackSilenceS9:
        return 220;
    case BattleUnitMotion::BlackSilenceS10:
        return 260;
    case BattleUnitMotion::BlackSilenceS11:
        return 320;
    case BattleUnitMotion::BlackSilenceS12:
    case BattleUnitMotion::BlackSilenceS13:
    case BattleUnitMotion::BlackSilenceS15:
    case BattleUnitMotion::Slash:
    case BattleUnitMotion::Penetrate:
        return 95;
    case BattleUnitMotion::Evade:
    case BattleUnitMotion::Guard:
    case BattleUnitMotion::Hit:
        return defaultGap;
    default:
        return defaultGap;
    }
}

BattleScene::KnockbackType BattleScene::GetKnockbackTypeForCurrentDice(
    const BattleUnit& attacker) const
{
    if (!activeActionValid)
    {
        return KnockbackType::Normal;
    }

    const std::vector<BattleUnit>& actorUnits = activeAction.actorIsAlly ? allies : enemies;
    bool attackerIsActiveActor =
        activeAction.actorIndex >= 0 &&
        activeAction.actorIndex < (int)actorUnits.size() &&
        &attacker == &actorUnits[activeAction.actorIndex];

    const BattlePage* page = attackerIsActiveActor
        ? &activeAction.actorPageRuntime
        : &activeAction.targetPageRuntime;
    int diceIndex = attackerIsActiveActor
        ? activeAction.actorDiceCursor
        : activeAction.targetDiceCursor;

    if (page == nullptr || page->dices.empty())
    {
        return KnockbackType::Normal;
    }

    diceIndex = (std::min)(diceIndex, (int)page->dices.size() - 1);
    const BattleDice& dice = page->dices[diceIndex];
    if (page->IsAreaAttack() || dice.skillType == SkillType::AreaAttack)
    {
        return KnockbackType::None;
    }

    switch (page->id)
    {
    case 2002: // 랑아 공방
    case 2008: // 크리스탈 아틀리에
    case 3004: // 화룡참
        return KnockbackType::AttackerMotionOnly;
    case 2005: // 묵 공방
    case 2006: // 로직 아틀리에
        return KnockbackType::Small;
    case 2009: // 휠스 인더스트리
    case 3021: // 염룡권
        return KnockbackType::Large;
    default:
        return KnockbackType::Normal;
    }
}

int BattleScene::GetKnockbackDistanceForCurrentDice(const BattleUnit& attacker) const
{
    switch (GetKnockbackTypeForCurrentDice(attacker))
    {
    case KnockbackType::Small:
        return 28;
    case KnockbackType::Normal:
        return 58;
    case KnockbackType::Large:
        return 92;
    case KnockbackType::None:
    case KnockbackType::AttackerMotionOnly:
    default:
        return 0;
    }
}

void BattleScene::ApplyHitKnockback(BattleUnit& attacker, BattleUnit& damagedUnit)
{
    const KnockbackType knockbackType = GetKnockbackTypeForCurrentDice(attacker);
    if (knockbackType == KnockbackType::None ||
        knockbackType == KnockbackType::AttackerMotionOnly)
    {
        damagedUnit.targetPosition = damagedUnit.position;
        return;
    }

    int direction = damagedUnit.position.x >= attacker.position.x ? 1 : -1;
    Vec2 knockbackTarget =
    {
        damagedUnit.position.x + direction * GetKnockbackDistanceForCurrentDice(attacker),
        damagedUnit.position.y
    };
    damagedUnit.targetPosition = ClampUnitPositionToBattleBounds(
        damagedUnit,
        knockbackTarget,
        GetMotionImage(damagedUnit));
}

BattleUnitMotion BattleScene::GetAttackMotion(DiceFaceType faceType) const
{
    switch (faceType)
    {
    case DiceFaceType::Penetrate:
        return BattleUnitMotion::Penetrate;
    case DiceFaceType::Hit:
        return BattleUnitMotion::Hit;
    default:
        return BattleUnitMotion::Slash;
    }
}

BattleUnitMotion BattleScene::GetDefenceMotion(DiceFaceType faceType) const
{
    if (faceType == DiceFaceType::Evade)
    {
        return BattleUnitMotion::Evade;
    }

    return BattleUnitMotion::Guard;
}

BattleUnitMotion BattleScene::GetPageDiceMotion(
    const BattleUnit& unit,
    const BattlePage& page,
    int diceIndex,
    DiceFaceType fallbackFaceType) const
{
    auto fallback = [&]()
        {
            return fallbackFaceType == DiceFaceType::Block || fallbackFaceType == DiceFaceType::Evade
                ? GetDefenceMotion(fallbackFaceType)
                : GetAttackMotion(fallbackFaceType);
        };

    if (unit.character.corePage.id == 1103 && page.id == 3019 &&
        unit.blackSilenceMotionImages[15] != nullptr)
    {
        return BattleUnitMotion::BlackSilenceS15;
    }

    if (unit.character.corePage.id == 1103 && page.id == 3015)
    {
        return diceIndex == 0
            ? BattleUnitMotion::BlackSilenceS3
            : BattleUnitMotion::BlackSilenceS4;
    }

    if (unit.character.corePage.id == 1103 && page.id == 3011)
    {
        return BattleUnitMotion::BlackSilenceS3;
    }

    if (unit.character.corePage.id == 2001 && page.id == 2008 &&
        diceIndex >= 0 && diceIndex < (int)page.dices.size() &&
        page.dices[diceIndex].IsCounter())
    {
        return BattleUnitMotion::Slash;
    }

    if (unit.character.corePage.id != 2001 || page.name == L"Furioso")
    {
        return fallback();
    }

    auto special = [&](int index)
        {
            if (index < 1 || index > 15 || unit.blackSilenceMotionImages[index] == nullptr)
            {
                return fallback();
            }
            return (BattleUnitMotion)((int)BattleUnitMotion::BlackSilenceS1 + index - 1);
        };

    const std::wstring name = ResourceManager::NormalizeBattlePageName(page.name);
    const int die = diceIndex + 1;
    bool isCounterDie = false;
    if (diceIndex >= 0 && diceIndex < (int)page.dices.size())
    {
        isCounterDie = page.dices[diceIndex].IsCounter();
    }

    if (name == L"느티나무공방")
    {
        if (die == 1) return special(8);
        if (die == 2) return special(9);
    }
    else if (name == L"랑아공방")
    {
        if (isCounterDie) return special(7);
        if (die == 1) return special(5);
        if (die == 2) return special(6);
        if (die == 3) return special(7);
    }
    else if (name == L"늙은소년공방")
    {
        if (die == 1) return BattleUnitMotion::Guard;
        if (die == 2) return BattleUnitMotion::Hit;
    }
    else if (name == L"알라스공방")
    {
        if (die == 1 || die == 2) return BattleUnitMotion::Penetrate;
    }
    else if (name == L"로직아틀리에")
    {
        if (die == 1) return special(1);
        if (die == 2) return special(2);
        if (die == 3) return special(11);
    }
    else if (name == L"묵공방")
    {
        if (die == 1) return special(3);
    }
    else if (name == L"뒤랑달")
    {
        if (die == 1) return special(12);
        if (die == 2) return special(13);
    }
    else if (name == L"크리스탈아틀리에")
    {
        if (isCounterDie) return BattleUnitMotion::Slash;
        if (die == 1) return BattleUnitMotion::Evade;
        if (die == 2 || die == 3) return special(15);
        if (die == 4) return BattleUnitMotion::Slash;
    }
    else if (name == L"휠스인더스트리")
    {
        if (die == 1) return special(10);
        if (die == 2) return BattleUnitMotion::Guard;
    }

    return fallback();
}

void BattleScene::SetUnitMotion(BattleUnit& unit, BattleUnitMotion motion)
{
    if (unit.IsDead())
    {
        unit.motion = BattleUnitMotion::Damaged;
        return;
    }
    if (unit.IsStaggered() && motion == BattleUnitMotion::Standing)
    {
        unit.motion = BattleUnitMotion::Damaged;
        return;
    }
    unit.motion = motion;
}

void BattleScene::ApplyStaggerDamageWithPopup(BattleUnit& unit, int damage)
{
    if (unit.cheatInvincible)
    {
        return;
    }
    bool wasStaggered = unit.IsStaggered();
    unit.TakeStaggerDamage(damage);
    if (!wasStaggered && unit.IsStaggered() && !unit.IsDead())
    {
        LogCombatEvent(L"StaggerInterrupt", &unit);
        CImage* image = GetMotionImage(unit);
        RECT bodyRect = GetBodyRect(unit);
        RECT spriteRect = GetSpriteDrawRect(unit, image);
        int centerX = (bodyRect.left + bodyRect.right) / 2;
        int centerY = (bodyRect.top + bodyRect.bottom) / 2;
        if (bodyRect.right <= bodyRect.left || bodyRect.bottom <= bodyRect.top)
        {
            centerX = (spriteRect.left + spriteRect.right) / 2;
            centerY = (spriteRect.top + spriteRect.bottom) / 2;
        }
        staggerPopupPosition = { centerX, centerY };
        staggerPopupTimer = 1.05f;
        staggerPopupVisible = true;
        unit.motion = BattleUnitMotion::Damaged;
    }
}
