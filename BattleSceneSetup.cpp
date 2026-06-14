#include "BattleScene.h"
#include "BattleUnit.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "GameDataManager.h"
#include "PlayerData.h"
#include "SoundManager.h"

#include <algorithm>
#include <random>

void BattleScene::SetupStage()
{
    battleBackground = resourceManager->GetImage(L"battle.bg");
    allies.clear();
    enemies.clear();

    if (stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase != XiaoBattlePhase::Phase2_XiaoEgo)
    {
        xiaoPhase = XiaoBattlePhase::Phase1_XiaoAndMiris;
    }
    else if (stagePreset != BattleStagePreset::XiaoEgo)
    {
        xiaoPhase = XiaoBattlePhase::None;
    }

    GameDataManager* gameDataManager = sceneManager->GetGameDataManager();
    if (gameDataManager->GetCorePage(1) == nullptr)
    {
        phase = BattlePhase::Defeat;
        battleLog = L"Battle data missing";
        return;
    }

    std::vector<BattleUnitTemplate> enemyTemplates;
    std::vector<BattleUnitTemplate> allyTemplates;
    const BattleStagePreset configurationPreset =
        stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase == XiaoBattlePhase::Phase1_XiaoAndMiris
        ? BattleStagePreset::XiaoAndMiris
        : stagePreset;
    gameDataManager->GetStageConfiguration(
        configurationPreset,
        stage,
        allyTemplates,
        enemyTemplates);

    PlayerData* playerData = sceneManager->GetPlayerData();
    if (playerData != nullptr)
    {
        const CharacterData* sedric = playerData->GetCharacterById(2);
        const CharacterData* maricha = playerData->GetCharacterById(5);

        for (BattleUnitTemplate& allyTemplate : allyTemplates)
        {
            if (allyTemplate.slotIndex == 2 && sedric != nullptr)
            {
                allyTemplate.name = L"세드릭";
                if (sedric->corePage.id == 1102)
                {
                    allyTemplate.imageKey = L"miris.standing";
                    allyTemplate.imagePrefix = L"miris";
                    allyTemplate.corePageId = 2101;
                    allyTemplate.standingSprite = {
                        { 440, 405, 600, 599 }, 79, 96, 40, 96 };
                    allyTemplate.bodyMetric = { 96, 108, 0, -18, 24, 0 };
                }
                else
                {
                    allyTemplate.imageKey = L"ketherlibrarian.standing";
                    allyTemplate.imagePrefix = L"ketherlibrarian";
                    allyTemplate.corePageId = 1;
                    allyTemplate.standingSprite = {
                        { 440, 405, 600, 599 }, 79, 96, 40, 96 };
                    allyTemplate.bodyMetric = { 88, 96, 0, -18, 24, 0 };
                }
            }
            else if (allyTemplate.slotIndex == 5 && maricha != nullptr)
            {
                allyTemplate.name = L"마리차";
                if (maricha->corePage.id == 1101)
                {
                    allyTemplate.imageKey = L"xiaodistort.standing";
                    allyTemplate.imagePrefix = L"xiaodistort";
                    allyTemplate.corePageId = 2102;
                    allyTemplate.standingSprite = {
                        { 440, 405, 600, 599 }, 79, 96, 40, 96 };
                    allyTemplate.bodyMetric = { 96, 112, 0, -18, 24, 0 };
                }
                else
                {
                    allyTemplate.imageKey = L"ketherlibrarian.standing";
                    allyTemplate.imagePrefix = L"ketherlibrarian";
                    allyTemplate.corePageId = 1;
                    allyTemplate.standingSprite = {
                        { 440, 405, 600, 599 }, 79, 96, 40, 96 };
                    allyTemplate.bodyMetric = { 88, 96, 0, -18, 24, 0 };
                }
            }
        }
    }
    if (stagePreset == BattleStagePreset::XiaoEgo)
    {
        stage = 4;
    }

    for (const BattleUnitTemplate& unitTemplate : enemyTemplates)
    {
        enemies.push_back(CreateUnit(unitTemplate));
    }

    for (const BattleUnitTemplate& unitTemplate : allyTemplates)
    {
        allies.push_back(CreateUnit(unitTemplate));
    }

    phase = BattlePhase::StageStart;
    turn = 0;
    selectedCardIndex = -1;
    selectedAllyIndex = 0;
    selectedAllySlotIndex = 0;
    isAllySlotExplicitlySelected = false;
    isAllyHandVisible = false;
    isSelectedAllySpeedDiceHovered = false;
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    HideSpeedDicePagePopup();
    hoveredCardIndex = -1;
    cardCacheWarmupIndex = 0;
    isClashAnimating = false;
    isReturningToHome = false;
    isClashButtonHovered = false;
    hasResolvedActionDice = false;
    hasStartedDiceMotion = false;
    hasArrivedForActiveAction = false;
    activeActionValid = false;
    consumeActorDice = true;
    consumeTargetDice = true;
    clashAllyIndex = -1;
    clashEnemyIndex = -1;
    currentDiceIndex = 0;
    clashTimer = 0.0f;
    currentBattleBgmTier = -1;
    lastHitWasHeavy = false;
    actionQueue.clear();
    battleEffects.clear();
    cinematic = BattleCinematic();
    furiosoCinematic = FuriosoCinematic();
    xiaoTransitioning = false;
    xiaoPhaseTurn = 0;
    lastXiaoTaotieTurn = -100;
    activeAction = BattleAction();
    actOverlayType = ActOverlayType::None;
    actOverlayTimer = 0.0f;
    isActOverlayBlocking = false;
    viewState = BattleViewState::Planning;
    StartNewTurn();
}

BattleUnit BattleScene::CreateUnit(const BattleUnitTemplate& unitTemplate)
{
    GameDataManager* gameDataManager = sceneManager->GetGameDataManager();
    CorePageData* corePage = gameDataManager->GetCorePage(unitTemplate.corePageId);
    if (corePage == nullptr)
    {
        corePage = gameDataManager->GetCorePage(1);
    }

    CharacterData character;
    character.id = unitTemplate.slotIndex;
    character.name = unitTemplate.name;
    character.team = unitTemplate.team;
    character.corePage = *corePage;

    BattleUnit unit;
    unit.InitFromCharacter(character);
    EnemyEncounterProfile enemyProfile;
    if (gameDataManager->GetEnemyEncounterProfile(
        unitTemplate.enemyProfileId,
        enemyProfile))
    {
        unit.enemyId = enemyProfile.enemyId;
        unit.baseSpeedDiceCount = enemyProfile.speedDiceCount;
        unit.maxHp = enemyProfile.maxHp;
        unit.hp = unit.maxHp;
        unit.maxStagger = enemyProfile.maxStagger;
        unit.stagger = unit.maxStagger;
        unit.maxLight = enemyProfile.maxLight;
        unit.light = enemyProfile.maxLight;
        unit.emotionLevel = enemyProfile.startEmotionLevel;
        unit.character.name = enemyProfile.name;
        unit.character.corePage.speedMin = enemyProfile.speedMin;
        unit.character.corePage.speedMax = enemyProfile.speedMax;
        unit.character.corePage.resistance = enemyProfile.resistance;
    }
    if (character.corePage.id == 2001 ||
        (unitTemplate.team == Team::Ally &&
            (character.corePage.id == 2101 ||
                character.corePage.id == 2102 ||
                character.corePage.id == 2103)))
    {
        unit.maxLight = 4;
        unit.light = 4;
    }
    unit.position = GetSlotPosition(unitTemplate.team, unitTemplate.slotIndex);
    unit.worldX = unit.position.x;
    unit.worldY = unit.position.y;
    unit.homePosition = unit.position;
    unit.targetPosition = unit.position;
    unit.speedDiceOffset = unitTemplate.speedDiceOffset;
    if (unitTemplate.team == Team::Ally &&
        (character.corePage.id == 1101 ||
            character.corePage.id == 2102 ||
            character.corePage.id == 2103))
    {
        unit.speedDiceOffset.y += 38;
    }
    unit.spriteAnchorOffset = unitTemplate.spriteAnchorOffset;
    unit.lightPipOffset = unitTemplate.lightPipOffset;
    unit.standingSprite = unitTemplate.standingSprite;
    unit.bodyMetric = unitTemplate.bodyMetric;
    unit.flipHorizontal = unitTemplate.flipHorizontal;
    unit.standingImage = resourceManager->GetImage(unitTemplate.imageKey);
    unit.moveImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".move");
    unit.slashImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".slash");
    unit.penetrateImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".penetrate");
    unit.hitImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".hit");
    unit.guardImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".guard");
    unit.evadeImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".evade");
    unit.damagedImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".damaged");
    for (int i = 1; i <= 15; ++i)
    {
        unit.blackSilenceMotionImages[i] = resourceManager->GetImage(unitTemplate.imagePrefix + L".s" + std::to_wstring(i));
    }
    if (unitTemplate.imagePrefix == L"xiaoego")
    {
        unit.blackSilenceMotionImages[15] = resourceManager->GetImage(L"xiaoego.special");
    }
    unit.position = ClampUnitPositionToBattleBounds(
        unit,
        unit.position,
        unit.standingImage);
    unit.worldX = unit.position.x;
    unit.worldY = unit.position.y;
    unit.homePosition = unit.position;
    unit.targetPosition = unit.position;

    for (const SkillData& skill : character.corePage.skills)
    {
        unit.AddPageToDeck(gameDataManager->CreateBattlePage(skill));
    }
    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());
    std::shuffle(unit.drawPile.begin(), unit.drawPile.end(), generator);
    unit.DrawPages(4);
    if (character.corePage.id == 2001)
    {
        unit.DrawPages(2);
    }

    return unit;
}

Vec2 BattleScene::GetSlotPosition(Team team, int slotIndex) const
{
    static const Vec2 enemySlots[5] =
    {
        { 610, 710 },
        { 835, 770 },
        { 835, 610 },
        { 480, 660 },
        { 960, 710 },
    };

    static const Vec2 allySlots[5] =
    {
        { 1335, 670 },
        { 1185, 610 },
        { 1185, 735 },
        { 1480, 610 },
        { 1480, 735 },
    };

    int index = slotIndex - 1;
    if (index < 0)
    {
        index = 0;
    }
    if (index > 4)
    {
        index = 4;
    }

    if (team == Team::Enemy)
    {
        if (stagePreset == BattleStagePreset::IndexProselytes)
        {
            static const Vec2 indexSlots[5] =
            {
                { 835, 770 },
                { 835, 610 },
                { 385, 770 },
                { 385, 610 },
                { 610, 690 },
            };
            return indexSlots[index];
        }
        return enemySlots[index];
    }

    return allySlots[index];
}

void BattleScene::RollSpeedDice()
{
    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());

    auto rollUnits = [&](std::vector<BattleUnit>& units)
        {
            for (BattleUnit& unit : units)
            {
                int minSpeed = unit.character.corePage.speedMin;
                int maxSpeed = unit.character.corePage.speedMax;
                if (minSpeed > maxSpeed)
                {
                    int temp = minSpeed;
                    minSpeed = maxSpeed;
                    maxSpeed = temp;
                }

                unit.speedDiceSlots.clear();
                int slotCount = unit.baseSpeedDiceCount + GetSpeed3PassiveBonus(unit);
                if (unit.emotionLevel >= 4)
                {
                    ++slotCount;
                }
                const bool isBroken =
                    unit.IsDead() ||
                    unit.IsStaggered() ||
                    IsXiaoPhase1Disabled(unit);
                std::uniform_int_distribution<int> distribution(minSpeed, maxSpeed);
                for (int slotIndex = 0; slotIndex < slotCount; ++slotIndex)
                {
                    SpeedDiceSlot slot;
                    slot.speedValue = isBroken ? 0 : distribution(generator);
                    unit.speedDiceSlots.push_back(slot);
                }
                std::stable_sort(
                    unit.speedDiceSlots.begin(),
                    unit.speedDiceSlots.end(),
                    [](const SpeedDiceSlot& a, const SpeedDiceSlot& b)
                    {
                        return a.speedValue > b.speedValue;
                    });
                if (!unit.speedDiceSlots.empty())
                {
                    unit.speedDice = unit.speedDiceSlots.front().speedValue;
                    unit.speed = unit.speedDiceSlots.front().speedValue;
                }
            }
        };

    rollUnits(allies);
    rollUnits(enemies);
    AssignEnemyBattlePages();
    HideSpeedDicePagePopup();
}

bool BattleScene::HasSpeed3Passive(const BattleUnit& unit) const
{
    return unit.character.corePage.HasSpeed3Passive();
}

int BattleScene::GetSpeed3PassiveBonus(const BattleUnit& unit) const
{
    return unit.character.corePage.GetSpeedDiceBonus(unit.emotionLevel);
}

void BattleScene::AssignEnemyBattlePages()
{
    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());
    GameDataManager* gameDataManager = sceneManager->GetGameDataManager();

    int focusTargetUnitIndex = -1;
    int focusTargetDiceIndex = 0;
    std::vector<int> livingAllyIndexes;
    for (int i = 0; i < (int)allies.size(); ++i)
    {
        if (!allies[i].IsDead() && !allies[i].speedDiceSlots.empty())
        {
            livingAllyIndexes.push_back(i);
        }
    }
    if (!livingAllyIndexes.empty())
    {
        std::uniform_int_distribution<int> targetDistribution(0, (int)livingAllyIndexes.size() - 1);
        focusTargetUnitIndex = livingAllyIndexes[targetDistribution(generator)];
        int diceCount = (int)allies[focusTargetUnitIndex].speedDiceSlots.size();
        if (diceCount > 1)
        {
            std::uniform_int_distribution<int> diceDistribution(0, diceCount - 1);
            focusTargetDiceIndex = diceDistribution(generator);
        }
    }

    auto getXiaoPattern = [&](const BattleUnit& enemy)
        {
            std::vector<int> pageIds;
            const int currentTurn = (std::max)(1, turn);
            if (enemy.enemyId == 4101)
            {
                switch ((currentTurn - 1) % 4)
                {
                case 0: pageIds = { 3004, 3005, currentTurn >= 5 ? 3008 : 3006 }; break;
                case 1: pageIds = { 3004, 3002, 3007 }; break;
                case 2: pageIds = { 3001, 3008, 3006 }; break;
                case 3: pageIds = { 3009, 3008 }; break;
                }
                if (enemy.emotionLevel >= 4)
                {
                    pageIds.push_back(currentTurn % 2 == 0 ? 3002 : 3020);
                }
            }
            else if (enemy.enemyId == 4102)
            {
                switch ((currentTurn - 1) % 4)
                {
                case 0: pageIds = { 3007, 3005, currentTurn >= 5 ? 3008 : 3003 }; break;
                case 1: pageIds = { 3021, 3008, 3003 }; break;
                case 2: pageIds = { 3007, 3005, 3003 }; break;
                case 3: pageIds = { 3021, 3005, 3003 }; break;
                }
                if (enemy.emotionLevel >= 4)
                {
                    pageIds.push_back(3002);
                }
            }
            else if (enemy.enemyId == 4103)
            {
                if (currentTurn == 1)
                {
                    pageIds = { 3013, 3005 };
                }
                else
                {
                    switch ((currentTurn - 2) % 6)
                    {
                    case 0: pageIds = { 3004, 3018, 3008 }; break;
                    case 1: pageIds = { 3013, 3016, 3015 }; break;
                    case 2: pageIds = { 3005, 3016, 3008 }; break;
                    case 3: pageIds = { 3013, 3018, 3012 }; break;
                    case 4: pageIds = { 3013, 3016, 3019 }; break;
                    case 5: pageIds = { 3005, 3016, 3018 }; break;
                    }
                }
                pageIds.push_back(3004);
                pageIds.push_back(3010);
                if (enemy.emotionLevel >= 4)
                {
                    pageIds.push_back(3022);
                }
            }
            return pageIds;
        };

    for (BattleUnit& enemy : enemies)
    {
        enemy.equippedPageIndex = -1;
        enemy.targetUnitIndex = -1;
        for (SpeedDiceSlot& slot : enemy.speedDiceSlots)
        {
            slot.battlePageId = -1;
            slot.handPageIndex = -1;
            slot.targetUnitIndex = -1;
            slot.targetDiceIndex = -1;
            slot.hasPage = false;
            slot.hasTarget = false;
            slot.isEnemyIntent = false;
            slot.resolved = false;
        }
        if (enemy.IsDead() || enemy.IsStaggered() || IsXiaoPhase1Disabled(enemy) ||
            allies.empty())
        {
            continue;
        }

        if (enemy.enemyId >= 4101 && enemy.enemyId <= 4103)
        {
            const std::vector<int> pattern = getXiaoPattern(enemy);
            const int assignmentCount = (std::min)(
                (int)enemy.speedDiceSlots.size(),
                (int)pattern.size());
            int enemyTargetUnitIdx = -1;
            for (int slotIndex = 0; slotIndex < assignmentCount; ++slotIndex)
            {
                SkillData* skill = gameDataManager->GetSkill(pattern[slotIndex]);
                if (skill == nullptr)
                {
                    continue;
                }

                int targetUnitIdx = -1;
                int targetDiceIdx = 0;
                if (stagePreset == BattleStagePreset::IndexProselytes)
                {
                    targetUnitIdx = focusTargetUnitIndex;
                    targetDiceIdx = focusTargetDiceIndex;
                }
                else if (!livingAllyIndexes.empty())
                {
                    std::uniform_int_distribution<int> dist(0, (int)livingAllyIndexes.size() - 1);
                    targetUnitIdx = livingAllyIndexes[dist(generator)];
                    int diceCount = (int)allies[targetUnitIdx].speedDiceSlots.size();
                    if (diceCount > 1)
                    {
                        std::uniform_int_distribution<int> diceDist(0, diceCount - 1);
                        targetDiceIdx = diceDist(generator);
                    }
                }

                if (targetUnitIdx < 0)
                {
                    continue;
                }

                SpeedDiceSlot& slot = enemy.speedDiceSlots[slotIndex];
                slot.battlePageId = skill->id;
                slot.equippedPage = gameDataManager->CreateBattlePage(*skill);
                slot.hasPage = true;
                slot.isEnemyIntent = true;
                slot.targetUnitIndex = targetUnitIdx;
                slot.targetDiceIndex = targetDiceIdx;
                slot.hasTarget = true;
                if (slotIndex == 0)
                {
                    enemyTargetUnitIdx = targetUnitIdx;
                }
                if (skill->id == 3019)
                {
                    lastXiaoTaotieTurn = xiaoPhaseTurn;
                }
            }
            enemy.targetUnitIndex = enemyTargetUnitIdx >= 0 ? enemyTargetUnitIdx : focusTargetUnitIndex;
            continue;
        }

        if (enemy.hand.empty())
        {
            continue;
        }

        bool forceTaotie = ShouldAutoUseXiaoTaotie(enemy);
        if (forceTaotie)
        {
            auto movePageToHand = [&](std::vector<BattlePage>& pages)
                {
                    auto found = std::find_if(
                        pages.begin(),
                        pages.end(),
                        [](const BattlePage& page) { return page.id == 3019; });
                    if (found == pages.end())
                    {
                        return false;
                    }
                    enemy.hand.push_back(*found);
                    pages.erase(found);
                    return true;
                };
            const bool alreadyInHand = std::any_of(
                enemy.hand.begin(),
                enemy.hand.end(),
                [](const BattlePage& page) { return page.id == 3019; });
            if (!alreadyInHand &&
                !movePageToHand(enemy.drawPile) &&
                !movePageToHand(enemy.discardPile))
            {
                forceTaotie = false;
            }
        }

        std::vector<int> availablePages;
        for (int pageIndex = 0; pageIndex < (int)enemy.hand.size(); ++pageIndex)
        {
            if (xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo &&
                enemy.character.corePage.id == 1103 &&
                enemy.hand[pageIndex].id == 3019 &&
                !forceTaotie)
            {
                continue;
            }
            availablePages.push_back(pageIndex);
        }

        for (SpeedDiceSlot& slot : enemy.speedDiceSlots)
        {
            if (slot.speedValue <= 0 || availablePages.empty())
            {
                continue;
            }

            int targetUnitIdx = -1;
            int targetDiceIdx = 0;
            if (stagePreset == BattleStagePreset::IndexProselytes)
            {
                targetUnitIdx = focusTargetUnitIndex;
                targetDiceIdx = focusTargetDiceIndex;
            }
            else if (!livingAllyIndexes.empty())
            {
                std::uniform_int_distribution<int> dist(0, (int)livingAllyIndexes.size() - 1);
                targetUnitIdx = livingAllyIndexes[dist(generator)];
                int diceCount = (int)allies[targetUnitIdx].speedDiceSlots.size();
                if (diceCount > 1)
                {
                    std::uniform_int_distribution<int> diceDist(0, diceCount - 1);
                    targetDiceIdx = diceDist(generator);
                }
            }

            if (targetUnitIdx < 0)
            {
                continue;
            }

            int pageListIndex = -1;
            if (forceTaotie)
            {
                for (int i = 0; i < (int)availablePages.size(); ++i)
                {
                    if (enemy.hand[availablePages[i]].id == 3019)
                    {
                        pageListIndex = i;
                        break;
                    }
                }
            }
            if (pageListIndex < 0)
            {
                std::uniform_int_distribution<int> pageDistribution(0, (int)availablePages.size() - 1);
                pageListIndex = pageDistribution(generator);
            }
            int pageIndex = availablePages[pageListIndex];
            BattlePage selectedPage = enemy.hand[pageIndex];
            if (selectedPage.id == 3019)
            {
                lastXiaoTaotieTurn = xiaoPhaseTurn;
                forceTaotie = false;
            }
            availablePages.erase(availablePages.begin() + pageListIndex);
            for (int& remainingPageIndex : availablePages)
            {
                if (remainingPageIndex > pageIndex)
                {
                    --remainingPageIndex;
                }
            }
            enemy.hand.erase(enemy.hand.begin() + pageIndex);
            enemy.equippedPageIndex = -1;
            enemy.targetUnitIndex = targetUnitIdx;

            slot.handPageIndex = -1;
            slot.battlePageId = selectedPage.id;
            slot.equippedPage = selectedPage;
            slot.hasPage = true;
            slot.isEnemyIntent = true;
            slot.targetUnitIndex = targetUnitIdx;
            slot.targetDiceIndex = targetDiceIdx;
            slot.hasTarget = true;
        }
    }
}

void BattleScene::ClearPlayerCardAssignments()
{
    for (BattleUnit& ally : allies)
    {
        ally.equippedPageIndex = -1;
        ally.targetUnitIndex = -1;
        for (int slotIndex = 0; slotIndex < (int)ally.speedDiceSlots.size(); ++slotIndex)
        {
            ally.CancelAssignedPage(slotIndex, true);
        }
    }

    selectedCardIndex = -1;
    selectedAllyIndex = 0;
    selectedAllySlotIndex = 0;
    isAllySlotExplicitlySelected = false;
    isAllyHandVisible = false;
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    arrowStart = {};
    arrowEnd = {};
}

void BattleScene::AutoAssignPlayerCards()
{
    ClearPlayerCardAssignments();

    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());
    bool assignedAny = false;

    for (int allyIndex = 0; allyIndex < (int)allies.size(); ++allyIndex)
    {
        BattleUnit& ally = allies[allyIndex];
        if (ally.IsDead() || ally.IsStaggered())
        {
            continue;
        }

        std::vector<std::pair<int, int>> availableTargets;
        for (int enemyIndex = 0; enemyIndex < (int)enemies.size(); ++enemyIndex)
        {
            const BattleUnit& enemy = enemies[enemyIndex];
            if (enemy.IsDead() || IsXiaoPhase1Disabled(enemy))
            {
                continue;
            }
            for (int slotIndex = 0; slotIndex < (int)enemy.speedDiceSlots.size(); ++slotIndex)
            {
                if (enemy.speedDiceSlots[slotIndex].speedValue > 0)
                {
                    availableTargets.push_back({ enemyIndex, slotIndex });
                }
            }
        }

        if (ally.hand.empty() || availableTargets.empty())
        {
            continue;
        }

        int remainingLight = ally.light;
        for (int slotIndex = 0; slotIndex < (int)ally.speedDiceSlots.size(); ++slotIndex)
        {
            SpeedDiceSlot& slot = ally.speedDiceSlots[slotIndex];
            if (slot.speedValue <= 0 || ally.hand.empty())
            {
                continue;
            }

            std::vector<int> availablePages;
            for (int pageIndex = 0; pageIndex < (int)ally.hand.size(); ++pageIndex)
            {
                const BattlePage& page = ally.hand[pageIndex];
                if (!page.dices.empty() && page.cost <= remainingLight)
                {
                    availablePages.push_back(pageIndex);
                }
            }
            if (availablePages.empty())
            {
                continue;
            }

            std::uniform_int_distribution<int> pageDistribution(0, (int)availablePages.size() - 1);
            int pageListIndex = pageDistribution(generator);
            int pageIndex = availablePages[pageListIndex];
            BattlePage selectedPage = ally.hand[pageIndex];
            remainingLight -= selectedPage.cost;

            std::uniform_int_distribution<int> targetDistribution(0, (int)availableTargets.size() - 1);
            const auto [enemyIndex, enemySlotIndex] = availableTargets[targetDistribution(generator)];

            slot.battlePageId = selectedPage.id;
            slot.handPageIndex = -1;
            slot.equippedPage = selectedPage;
            slot.targetUnitIndex = enemyIndex;
            slot.targetDiceIndex = enemySlotIndex;
            slot.hasPage = true;
            slot.hasTarget = true;
            slot.isEnemyIntent = false;
            slot.resolved = false;

            ally.hand.erase(ally.hand.begin() + pageIndex);
            ally.equippedPageIndex = -1;
            ally.targetUnitIndex = enemyIndex;
            assignedAny = true;

            if (allyIndex == 0 && slotIndex == 0)
            {
                selectedCardIndex = -1;
                selectedTargetEnemyIndex = enemyIndex;
                isTargeting = true;
                isTargetLocked = true;
                arrowStart = GetSpeedDiceCenter(ally, slotIndex);
                arrowEnd = GetSpeedDiceCenter(enemies[enemyIndex], enemySlotIndex);
            }
        }
    }

    battleLog = assignedAny ? L"Auto assignment complete." : L"No valid automatic assignment.";
}

void BattleScene::ResetBattle()
{
    if (stagePreset == BattleStagePreset::XiaoEgo)
    {
        xiaoPhase = XiaoBattlePhase::Phase1_XiaoAndMiris;
    }
    SetupStage();
    battleLog = L"Battle reset.";
}

bool BattleScene::IsXiaoPhase1Disabled(const BattleUnit& unit) const
{
    return stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase == XiaoBattlePhase::Phase1_XiaoAndMiris &&
        unit.character.corePage.id == 1101 &&
        unit.hp <= 100;
}

void BattleScene::UpdateXiaoBattleState()
{
    if (stagePreset != BattleStagePreset::XiaoEgo ||
        xiaoPhase != XiaoBattlePhase::Phase1_XiaoAndMiris ||
        xiaoTransitioning)
    {
        return;
    }

    BattleUnit* xiao = nullptr;
    int xiaoIndex = -1;
    bool mirisAlive = false;
    for (int enemyIndex = 0; enemyIndex < (int)enemies.size(); ++enemyIndex)
    {
        BattleUnit& enemy = enemies[enemyIndex];
        if (enemy.character.corePage.id == 1101)
        {
            xiao = &enemy;
            xiaoIndex = enemyIndex;
        }
        else if (enemy.character.corePage.id == 1102 && !enemy.IsDead())
        {
            mirisAlive = true;
        }
    }
    if (xiao == nullptr)
    {
        return;
    }

    if (xiao->hp <= 100)
    {
        xiao->hp = 100;
        xiao->isAlive = true;
        xiao->isDeathAnimating = false;
        xiao->isDeathVisualRemoved = false;
        xiao->motion = BattleUnitMotion::Damaged;
        xiao->speedDiceSlots.clear();
        xiao->equippedPageIndex = -1;
        xiao->targetUnitIndex = -1;
        actionQueue.erase(
            std::remove_if(
                actionQueue.begin(),
                actionQueue.end(),
                [xiaoIndex](const BattleAction& action)
                {
                    return (action.actorIsAlly && action.targetIndex == xiaoIndex) ||
                        (!action.actorIsAlly && action.actorIndex == xiaoIndex);
                }),
            actionQueue.end());
        if (activeActionValid &&
            ((activeAction.actorIsAlly && activeAction.targetIndex == xiaoIndex) ||
                (!activeAction.actorIsAlly && activeAction.actorIndex == xiaoIndex)))
        {
            StartNextAction();
        }
    }

    if (!mirisAlive && xiao->hp <= 100)
    {
        StartXiaoPhase2Transition();
    }
}

void BattleScene::StartXiaoPhase2Transition()
{
    if (xiaoTransitioning ||
        stagePreset != BattleStagePreset::XiaoEgo ||
        xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo)
    {
        return;
    }

    xiaoTransitioning = true;
    if (sceneManager->GetSoundManager() != nullptr)
    {
        sceneManager->GetSoundManager()->Play(
            L"Asset\\Audio\\Ch6_Xiao_MapChange.ogg");
    }
    isActOverlayBlocking = true;
    isClashAnimating = false;
    isReturningToHome = false;
    activeActionValid = false;
    actionQueue.clear();
    battleEffects.clear();
    cinematic = BattleCinematic();
    furiosoCinematic = FuriosoCinematic();
    ClearPlayerCardAssignments();
    HideSpeedDicePagePopup();

    for (BattleUnit& ally : allies)
    {
        ally.position = ClampUnitPositionToBattleBounds(
            ally,
            GetSlotPosition(Team::Ally, ally.character.id),
            GetMotionImage(ally));
        ally.worldX = ally.position.x;
        ally.worldY = ally.position.y;
        ally.homePosition = ally.position;
        ally.targetPosition = ally.position;
        if (ally.IsDead())
        {
            continue;
        }
        ally.hand.clear();
        ally.drawPile.clear();
        ally.discardPile.clear();
        GameDataManager* gameDataManager = sceneManager->GetGameDataManager();
        for (const SkillData& skill : ally.character.corePage.skills)
        {
            ally.AddPageToDeck(gameDataManager->CreateBattlePage(skill));
        }
        static std::mt19937 phaseGenerator(std::random_device{}());
        std::shuffle(ally.drawPile.begin(), ally.drawPile.end(), phaseGenerator);
        ally.DrawPages(4);
        if (ally.character.corePage.id == 2001)
        {
            ally.DrawPages(2);
        }
        ally.RecoverStagger(ally.maxStagger);
        ally.staggeredTurns = 0;
        ally.RecoverLight(ally.maxLight);
        ally.motion = BattleUnitMotion::Standing;
    }

    enemies.clear();
    BattleUnitTemplate xiaoEgoTemplate
    {
        L"\xC0E4\xC624 E.G.O", Team::Enemy, 1,
        L"xiaoego.standing", L"xiaoego", 1103,
        { 0, 0 }, { 0, 0 }, { 0, 0 },
        { { 440, 405, 600, 599 }, 88, 107, 44, 107 },
        { 108, 130, 0, -18, 24, 0 },
        true,
        4103
    };
    enemies.push_back(CreateUnit(xiaoEgoTemplate));
    BattleUnit& xiaoEgo = enemies.back();

    xiaoPhase = XiaoBattlePhase::Phase2_XiaoEgo;
    CImage* xiaoMap = resourceManager->GetImage(L"battle.xiao.bg");
    if (xiaoMap != nullptr && !xiaoMap->IsNull())
    {
        battleBackground = xiaoMap;
    }
    xiaoPhaseTurn = 0;
    lastXiaoTaotieTurn = -100;
    turn = 0;
    selectedCardIndex = -1;
    selectedAllyIndex = 0;
    selectedAllySlotIndex = 0;
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    isAllyHandVisible = false;
    xiaoTransitioning = false;
    isActOverlayBlocking = false;
    battleLog = L"Xiao E.G.O phase.";
    StartNewTurn();
}

bool BattleScene::ShouldAutoUseXiaoTaotie(const BattleUnit& unit) const
{
    if (xiaoPhase != XiaoBattlePhase::Phase2_XiaoEgo ||
        unit.character.corePage.id != 1103)
    {
        return false;
    }
    const bool lowHp = unit.maxHp > 0 && unit.hp * 100 <= unit.maxHp * 30;
    const bool firstLowHpUse = lowHp && lastXiaoTaotieTurn < 0;
    const bool periodicUse =
        xiaoPhaseTurn >= 4 &&
        xiaoPhaseTurn - lastXiaoTaotieTurn >= 4;
    return firstLowHpUse || periodicUse;
}

void BattleScene::ProcessSceneEndStatuses()
{
    auto processUnits = [](std::vector<BattleUnit>& units)
        {
            for (BattleUnit& unit : units)
            {
                if (unit.IsDead())
                {
                    continue;
                }

                for (StatusEffect& status : unit.statuses)
                {
                    if (status.type == StatusEffectType::Burn && status.stack > 0)
                    {
                        const int burnDamage = status.stack;
                        if (unit.enemyId != 4103)
                        {
                            unit.TakeDamage(burnDamage);
                            unit.TakeStaggerDamage(burnDamage / 2);
                        }
                        status.stack = status.stack * 2 / 3;
                    }
                }

                unit.statuses.erase(
                    std::remove_if(
                        unit.statuses.begin(),
                        unit.statuses.end(),
                        [](const StatusEffect& status)
                        {
                            return status.stack <= 0;
                        }),
                    unit.statuses.end());
                unit.ClearCurrentBuffs();
            }
        };

    processUnits(allies);
    processUnits(enemies);
}

void BattleScene::StartNewTurn()
{
    if (!HasLivingUnit(enemies))
    {
        if (stagePreset == BattleStagePreset::XiaoEgo &&
            xiaoPhase == XiaoBattlePhase::Phase1_XiaoAndMiris)
        {
            StartXiaoPhase2Transition();
            return;
        }
        phase = BattlePhase::Victory;
        battleLog = L"Victory.";
        actOverlayType = ActOverlayType::Victory;
        actOverlayTimer = 0.0f;
        isActOverlayBlocking = false;
        QueueBattleSound(BattleSoundCue::Victory);
        return;
    }
    if (!HasLivingUnit(allies))
    {
        phase = BattlePhase::Defeat;
        battleLog = L"Defeat.";
        actOverlayType = ActOverlayType::Defeat;
        actOverlayTimer = 0.0f;
        isActOverlayBlocking = false;
        QueueBattleSound(BattleSoundCue::Defeat);
        return;
    }

    const bool isFirstScene = turn == 0;
    ++turn;
    if (xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo)
    {
        ++xiaoPhaseTurn;
    }
    QueueBattleSound(BattleSoundCue::RoundStart);
    phase = BattlePhase::DiceRoll;
    selectedCardIndex = -1;
    selectedAllyIndex = 0;
    selectedAllySlotIndex = 0;
    isAllySlotExplicitlySelected = false;
    isAllyHandVisible = false;
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    isReturningToHome = false;
    activeActionValid = false;
    viewState = BattleViewState::Planning;
    HideSpeedDicePagePopup();
    actionQueue.clear();
    auto tickStatuses = [](std::vector<BattleUnit>& units)
        {
            for (BattleUnit& unit : units)
            {
                for (StatusEffect& status : unit.statuses)
                {
                    if (status.duration > 0)
                    {
                        --status.duration;
                    }
                }
                unit.statuses.erase(
                    std::remove_if(unit.statuses.begin(), unit.statuses.end(), [](const StatusEffect& status)
                        {
                            return status.duration == 0;
                        }),
                    unit.statuses.end());
            }
        };
    tickStatuses(allies);
    tickStatuses(enemies);
    auto updateStaggerState = [](BattleUnit& unit)
        {
            if (unit.IsDead() || !unit.IsStaggered())
            {
                return;
            }

            if (unit.staggeredTurns > 0)
            {
                --unit.staggeredTurns;
            }
            if (unit.staggeredTurns <= 0)
            {
                unit.RecoverStagger(unit.maxStagger);
                unit.motion = BattleUnitMotion::Standing;
            }
            else
            {
                unit.motion = BattleUnitMotion::Damaged;
            }
        };
    for (BattleUnit& unit : allies)
    {
        if (unit.IsDead())
        {
            continue;
        }
        unit.storedDefenceDices.clear();
        unit.storedDefencePage = BattlePage();
        unit.storedCounterDices.clear();
        unit.storedCounterPage = BattlePage();
        unit.reverseScaleTriggeredThisScene = false;
        unit.PromoteNextBuffs();
        unit.RecycleUsedPages();
        unit.TryLevelUpEmotion();
        unit.RecoverLight(1);
        if (!isFirstScene)
        {
            unit.DrawPages(1);
        }
        for (const BattlePage& page : unit.hand)
        {
            ApplyBattlePageEffects(
                page,
                BattlePageEffectTrigger::SceneStart,
                unit,
                unit);
        }
        updateStaggerState(unit);
    }
    for (BattleUnit& unit : enemies)
    {
        if (unit.IsDead())
        {
            continue;
        }
        unit.storedDefenceDices.clear();
        unit.storedDefencePage = BattlePage();
        unit.storedCounterDices.clear();
        unit.storedCounterPage = BattlePage();
        unit.reverseScaleTriggeredThisScene = false;
        unit.PromoteNextBuffs();
        unit.RecycleUsedPages();
        unit.TryLevelUpEmotion();
        unit.RecoverLight(1);
        if (!isFirstScene)
        {
            unit.DrawPages(1);
        }
        for (const BattlePage& page : unit.hand)
        {
            ApplyBattlePageEffects(
                page,
                BattlePageEffectTrigger::SceneStart,
                unit,
                unit);
        }
        updateStaggerState(unit);
    }
    auto addStatus = [](BattleUnit& unit, StatusEffectType type, int amount)
        {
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
    auto applyPendingStatuses = [&](BattleUnit& unit)
        {
            if (unit.pendingStrength > 0)
            {
                addStatus(unit, StatusEffectType::Strength, unit.pendingStrength);
                unit.pendingStrength = 0;
            }
            if (unit.pendingEndurance > 0)
            {
                addStatus(unit, StatusEffectType::Endurance, unit.pendingEndurance);
                unit.pendingEndurance = 0;
            }
            if (unit.pendingBleed > 0)
            {
                addStatus(unit, StatusEffectType::Bleed, unit.pendingBleed);
                unit.pendingBleed = 0;
            }
            if (unit.pendingVulnerable > 0)
            {
                addStatus(unit, StatusEffectType::Vulnerable, unit.pendingVulnerable);
                unit.pendingVulnerable = 0;
            }
        };
    for (BattleUnit& ally : allies)
    {
        if (!ally.IsDead())
        {
            applyPendingStatuses(ally);
        }
    }
    for (BattleUnit& enemy : enemies)
    {
        if (!enemy.IsDead())
        {
            applyPendingStatuses(enemy);
        }
    }
    if (stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase == XiaoBattlePhase::Phase1_XiaoAndMiris)
    {
        BattleUnit* xiao = nullptr;
        BattleUnit* miris = nullptr;
        for (BattleUnit& enemy : enemies)
        {
            if (enemy.character.corePage.id == 1101) xiao = &enemy;
            if (enemy.character.corePage.id == 1102) miris = &enemy;
        }
        if (xiao != nullptr && !xiao->IsDead() && !IsXiaoPhase1Disabled(*xiao))
        {
            addStatus(*xiao, StatusEffectType::Strength, 1);
        }
        if (miris != nullptr && !miris->IsDead())
        {
            addStatus(*miris, StatusEffectType::Protection, 1);
            if (xiao != nullptr && !xiao->IsDead())
            {
                addStatus(*xiao, StatusEffectType::Protection, 1);
            }
        }
    }
    else if (stagePreset == BattleStagePreset::XiaoEgo &&
        xiaoPhase == XiaoBattlePhase::Phase2_XiaoEgo)
    {
        for (BattleUnit& ally : allies)
        {
            if (!ally.IsDead())
            {
                addStatus(ally, StatusEffectType::Burn, 2);
            }
        }
        for (BattleUnit& enemy : enemies)
        {
            if (!enemy.IsDead())
            {
                addStatus(enemy, StatusEffectType::Strength, 1);
            }
        }
    }
    cardCacheWarmupIndex = 0;
    RollSpeedDice();
    actOverlayType = ActOverlayType::Start;
    actOverlayTimer = 0.0f;
    isActOverlayBlocking = true;
    battleLog = L"Turn " + std::to_wstring(turn) + L": choose a page.";
}
