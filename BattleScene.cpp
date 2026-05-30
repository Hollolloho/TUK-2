#include "BattleScene.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "GameDataManager.h"
#include "Renderer.h"

#include <cmath>
#include <random>

BattleScene::BattleScene(SceneManager* manager, ResourceManager* resource)
    : sceneManager(manager), resourceManager(resource)
{
}

void BattleScene::Enter(const RECT& rt)
{
    backgroundRect = rt;
    int centerX = (rt.left + rt.right) / 2;
    clashButtonRect = { centerX - 90, 24, centerX + 90, 64 };
    battleBackground = resourceManager->GetImage(L"battle.bg");
    cardImage = resourceManager->GetImage(L"ui.card");
    diceImage = resourceManager->GetImage(L"ui.dice");
    SetupStage();
}

void BattleScene::Finish()
{
    battleBackground = nullptr;
    cardImage = nullptr;
    diceImage = nullptr;
    allies.clear();
    enemies.clear();
}

void BattleScene::Update(DeltaTime deltaTime)
{
    UpdateClashAnimation(deltaTime);
}

void BattleScene::Render(HDC hdc)
{
    SetStretchBltMode(hdc, HALFTONE);
    SetBrushOrgEx(hdc, 0, 0, nullptr);

    bool cameraApplied = BeginBattleCamera(hdc);

    Renderer::DrawImage(hdc, battleBackground, backgroundRect);

    for (const BattleUnit& ally : allies)
    {
        DrawUnitSprite(hdc, ally);
        DrawSpeedDice(hdc, ally);
    }
    for (const BattleUnit& enemy : enemies)
    {
        DrawUnitSprite(hdc, enemy);
        DrawSpeedDice(hdc, enemy);
    }

    DrawTargetArrow(hdc);
    if (isEnemyIntentVisible)
    {
        DrawArrow(hdc, enemyIntentArrowStart, enemyIntentArrowEnd, RGB(255, 70, 190), RGB(110, 0, 80));
    }

    EndBattleCamera(hdc, cameraApplied);

    DrawClashOverlay(hdc);
    DrawClashButton(hdc);

    std::wstring title = L"Battle Scene - Phase: ";
    title += GetPhaseText();
    TextOut(hdc, 40, 30, title.c_str(), (int)title.length());

    std::wstring turnText = L"Turn: " + std::to_wstring(turn);
    TextOut(hdc, 40, 60, turnText.c_str(), (int)turnText.length());
    TextOut(hdc, 40, 90, battleLog.c_str(), (int)battleLog.length());

    int enemyStatusX = 40;
    int allyStatusX = backgroundRect.right - 320;
    int statusY = 120;

    TextOut(hdc, enemyStatusX + 40, statusY - 30, L"Enemies", lstrlen(L"Enemies"));
    for (int i = 0; i < (int)enemies.size(); ++i)
    {
        DrawUnit(hdc, enemies[i], enemyStatusX, statusY + i * 88);
    }

    TextOut(hdc, allyStatusX + 40, statusY - 30, L"Allies", lstrlen(L"Allies"));
    for (int i = 0; i < (int)allies.size(); ++i)
    {
        DrawUnit(hdc, allies[i], allyStatusX, statusY + i * 88);
    }

    TextOut(hdc, 40, 560, L"Click: advance battle", lstrlen(L"Click: advance battle"));

    if (!allies.empty())
    {
        DrawHand(hdc, allies[0]);
    }
}

void BattleScene::OnMouseDown(int x, int y)
{
    if (IsPointInRect(x, y, clashButtonRect))
    {
        StartClashAnimation();
        return;
    }

    if (TrySelectCard(x, y))
    {
        return;
    }

    if (isTargeting)
    {
        if (TrySelectTargetDice(x, y))
        {
            battleLog = L"Target selected.";
        }
        return;
    }

    if (TryShowEnemyIntent(x, y))
    {
        return;
    }
}

void BattleScene::OnMouseUp(int x, int y)
{
    (void)x;
    (void)y;
}

void BattleScene::OnRightMouseDown(int x, int y)
{
    (void)x;
    (void)y;

    if (!isTargeting)
    {
        return;
    }

    isTargeting = false;
    isTargetLocked = false;
    isEnemyIntentVisible = false;
    visibleEnemyIntentIndex = -1;
    selectedCardIndex = -1;
    selectedTargetEnemyIndex = -1;
    battleLog = L"Target canceled.";
}

void BattleScene::OnMouseMove(int x, int y)
{
    if (isTargeting && !isTargetLocked)
    {
        int targetIndex = HitTestEnemySpeedDice(x, y);
        if (targetIndex >= 0)
        {
            arrowEnd = GetSpeedDiceCenter(enemies[targetIndex]);
        }
        else
        {
            arrowEnd = { x, y };
        }
    }
}

void BattleScene::SetupStage()
{
    allies.clear();
    enemies.clear();

    GameDataManager* gameDataManager = sceneManager->GetGameDataManager();
    if (gameDataManager->GetCorePage(1) == nullptr)
    {
        phase = BattlePhase::Defeat;
        battleLog = L"Battle data missing";
        return;
    }

    std::vector<BattleUnitTemplate> enemyTemplates =
    {
        { L"Pete", Team::Enemy, 1, L"pete.standing", L"pete", 1001, { -35, -330 } },
        { L"Lenny", Team::Enemy, 2, L"lenny.standing", L"lenny", 1002, { 0, -360 } },
        { L"Mangchi", Team::Enemy, 3, L"mangchi.standing", L"mangchi", 1003, { 10, -315 } },
    };

    std::vector<BattleUnitTemplate> allyTemplates =
    {
        { L"Roland", Team::Ally, 1, L"roland.standing", L"roland", 1, { 0, -330 } },
    };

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
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    isEnemyIntentVisible = false;
    visibleEnemyIntentIndex = -1;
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
    unit.position = GetSlotPosition(unitTemplate.team, unitTemplate.slotIndex);
    unit.homePosition = unit.position;
    unit.targetPosition = unit.position;
    unit.speedDiceOffset = unitTemplate.speedDiceOffset;
    unit.standingImage = resourceManager->GetImage(unitTemplate.imageKey);
    unit.moveImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".move");
    unit.slashImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".slash");
    unit.penetrateImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".penetrate");
    unit.hitImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".hit");
    unit.guardImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".guard");
    unit.evadeImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".evade");
    unit.damagedImage = resourceManager->GetImage(unitTemplate.imagePrefix + L".damaged");

    for (const SkillData& skill : character.corePage.skills)
    {
        unit.AddPageToHand(CreateBattlePage(skill));
    }

    return unit;
}

Vec2 BattleScene::GetSlotPosition(Team team, int slotIndex) const
{
    static const Vec2 enemySlots[5] =
    {
        { 576, 864 },
        { 768, 918 },
        { 768, 810 },
        { 480, 810 },
        { 960, 864 },
    };

    static const Vec2 allySlots[5] =
    {
        { 1536, 864 },
        { 1344, 918 },
        { 1344, 810 },
        { 1728, 810 },
        { 1152, 864 },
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
        return enemySlots[index];
    }

    return allySlots[index];
}

void BattleScene::AdvanceBattle()
{
    if (phase == BattlePhase::Victory || phase == BattlePhase::Defeat)
    {
        sceneManager->ChangeScene(SceneType::Result);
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

                std::uniform_int_distribution<int> distribution(minSpeed, maxSpeed);
                unit.speedDice = distribution(generator);
                unit.speed = unit.speedDice;
            }
        };

    rollUnits(allies);
    rollUnits(enemies);
    AssignEnemyBattlePages();
    isEnemyIntentVisible = false;
    visibleEnemyIntentIndex = -1;
}

void BattleScene::AssignEnemyBattlePages()
{
    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());

    for (BattleUnit& enemy : enemies)
    {
        enemy.equippedPageIndex = -1;
        enemy.targetUnitIndex = -1;
        if (enemy.IsDead() || enemy.hand.empty() || allies.empty())
        {
            continue;
        }

        std::uniform_int_distribution<int> pageDistribution(0, (int)enemy.hand.size() - 1);
        enemy.equippedPageIndex = pageDistribution(generator);

        std::vector<int> livingAllyIndexes;
        for (int i = 0; i < (int)allies.size(); ++i)
        {
            if (!allies[i].IsDead())
            {
                livingAllyIndexes.push_back(i);
            }
        }

        if (!livingAllyIndexes.empty())
        {
            std::uniform_int_distribution<int> targetDistribution(0, (int)livingAllyIndexes.size() - 1);
            enemy.targetUnitIndex = livingAllyIndexes[targetDistribution(generator)];
        }
    }
}

void BattleScene::StartNewTurn()
{
    if (!HasLivingUnit(enemies))
    {
        phase = BattlePhase::Victory;
        battleLog = L"Victory.";
        return;
    }
    if (!HasLivingUnit(allies))
    {
        phase = BattlePhase::Defeat;
        battleLog = L"Defeat.";
        return;
    }

    ++turn;
    phase = BattlePhase::DiceRoll;
    selectedCardIndex = -1;
    selectedTargetEnemyIndex = -1;
    isTargeting = false;
    isTargetLocked = false;
    isReturningToHome = false;
    activeActionValid = false;
    actionQueue.clear();
    RollSpeedDice();
    battleLog = L"Turn " + std::to_wstring(turn) + L": choose a page.";
}

void BattleScene::BuildActionQueue()
{
    actionQueue.clear();

    bool playerActionAdded = false;
    if (!allies.empty() && selectedCardIndex >= 0 && selectedTargetEnemyIndex >= 0 &&
        selectedTargetEnemyIndex < (int)enemies.size() && !enemies[selectedTargetEnemyIndex].IsDead())
    {
        BattleAction action;
        action.actorIsAlly = true;
        action.actorIndex = 0;
        action.targetIndex = selectedTargetEnemyIndex;
        action.actorPageIndex = selectedCardIndex;
        action.targetPageIndex = enemies[selectedTargetEnemyIndex].equippedPageIndex;
        action.isClash = enemies[selectedTargetEnemyIndex].targetUnitIndex == 0;
        actionQueue.push_back(action);
        playerActionAdded = true;
    }

    for (int i = 0; i < (int)enemies.size(); ++i)
    {
        BattleUnit& enemy = enemies[i];
        if (enemy.IsDead() || enemy.equippedPageIndex < 0 || enemy.targetUnitIndex < 0)
        {
            continue;
        }

        if (playerActionAdded && i == selectedTargetEnemyIndex && enemy.targetUnitIndex == 0)
        {
            continue;
        }

        BattleAction action;
        action.actorIsAlly = false;
        action.actorIndex = i;
        action.targetIndex = enemy.targetUnitIndex;
        action.actorPageIndex = enemy.equippedPageIndex;
        action.targetPageIndex = -1;
        action.isClash = false;
        actionQueue.push_back(action);
    }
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

BattlePage* BattleScene::GetEquippedPage(BattleUnit& unit)
{
    if (unit.equippedPageIndex < 0 || unit.equippedPageIndex >= (int)unit.hand.size())
    {
        return nullptr;
    }

    return &unit.hand[unit.equippedPageIndex];
}

void BattleScene::StartNextAction()
{
    activeActionValid = false;
    hasResolvedActionDice = false;
    currentDiceIndex = 0;

    if (actionQueue.empty())
    {
        activeActionValid = false;
        isReturningToHome = true;
        battleLog = L"Turn end.";
        return;
    }

    activeAction = actionQueue.front();
    actionQueue.erase(actionQueue.begin());

    BattleUnit* actor = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    BattleUnit* target = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
    if (actor == nullptr || target == nullptr || actor->IsDead() || target->IsDead())
    {
        StartNextAction();
        return;
    }

    activeActionValid = true;
    lastActorRoll = 0;
    lastTargetRoll = 0;
    lastDamage = 0;
    lastActorFaceType = DiceFaceType::Slash;
    lastTargetFaceType = DiceFaceType::Slash;
    lastActorPageName = L"";
    lastTargetPageName = L"";
    clashAllyIndex = activeAction.actorIsAlly ? activeAction.actorIndex : activeAction.targetIndex;
    clashEnemyIndex = activeAction.actorIsAlly ? activeAction.targetIndex : activeAction.actorIndex;
    clashTimer = 0.0f;

    Vec2 middle{};
    middle.x = (actor->position.x + target->position.x) / 2;
    middle.y = (actor->position.y + target->position.y) / 2;
    actor->targetPosition = { middle.x + (activeAction.actorIsAlly ? 90 : -90), middle.y };
    target->targetPosition = { middle.x + (activeAction.actorIsAlly ? -90 : 90), middle.y };
    SetUnitMotion(*actor, BattleUnitMotion::Move);
    SetUnitMotion(*target, BattleUnitMotion::Move);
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
        damage = ApplyHpResistance(damage, allyDice.faceType, *enemy);
        enemy->TakeDamage(damage);
        battleLog = ally->character.name + L" wins clash: " +
            std::to_wstring(allyRoll) + L" vs " +
            std::to_wstring(enemyRoll) + L", damage " +
            std::to_wstring(damage);
    }
    else
    {
        int damage = enemyRoll - allyRoll;
        damage = ApplyHpResistance(damage, enemyDice.faceType, *ally);
        ally->TakeDamage(damage);
        battleLog = enemy->character.name + L" wins clash: " +
            std::to_wstring(enemyRoll) + L" vs " +
            std::to_wstring(allyRoll) + L", damage " +
            std::to_wstring(damage);
    }

    if (selectedTargetEnemyIndex >= 0 && selectedTargetEnemyIndex < (int)enemies.size())
    {
        arrowEnd = GetSpeedDiceCenter(enemies[selectedTargetEnemyIndex]);
    }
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
    StartNextAction();
}

void BattleScene::UpdateClashAnimation(DeltaTime deltaTime)
{
    auto moveToward = [](Vec2& current, const Vec2& target, float amount)
        {
            current.x += (int)((target.x - current.x) * amount);
            current.y += (int)((target.y - current.y) * amount);
        };

    if (isReturningToHome)
    {
        bool allReturned = true;
        for (BattleUnit& ally : allies)
        {
            SetUnitMotion(ally, BattleUnitMotion::Move);
            moveToward(ally.position, ally.homePosition, 0.22f);
            int dx = ally.position.x - ally.homePosition.x;
            int dy = ally.position.y - ally.homePosition.y;
            if (dx * dx + dy * dy <= 100)
            {
                ally.position = ally.homePosition;
            }
            else
            {
                allReturned = false;
            }
        }
        for (BattleUnit& enemy : enemies)
        {
            SetUnitMotion(enemy, BattleUnitMotion::Move);
            moveToward(enemy.position, enemy.homePosition, 0.22f);
            int dx = enemy.position.x - enemy.homePosition.x;
            int dy = enemy.position.y - enemy.homePosition.y;
            if (dx * dx + dy * dy <= 100)
            {
                enemy.position = enemy.homePosition;
            }
            else
            {
                allReturned = false;
            }
        }

        if (allReturned)
        {
            for (BattleUnit& ally : allies)
            {
                ally.position = ally.homePosition;
                SetUnitMotion(ally, BattleUnitMotion::Standing);
            }
            for (BattleUnit& enemy : enemies)
            {
                enemy.position = enemy.homePosition;
                SetUnitMotion(enemy, BattleUnitMotion::Standing);
            }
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

    if (clashTimer < 0.55f)
    {
        moveToward(actor.position, actor.targetPosition, 0.22f);
        moveToward(target.position, target.targetPosition, 0.22f);
        return;
    }

    if (clashTimer < 1.15f && !hasResolvedActionDice)
    {
        if (!ResolveCurrentActionDice(actor, target))
        {
            StartNextAction();
            return;
        }
        hasResolvedActionDice = true;
        return;
    }

    if (clashTimer < 1.8f)
    {
        return;
    }

    SetUnitMotion(actor, BattleUnitMotion::Standing);
    SetUnitMotion(target, BattleUnitMotion::Standing);

    ++currentDiceIndex;
    hasResolvedActionDice = false;
    clashTimer = 0.55f;

    BattlePage* actorPage = activeAction.actorIsAlly ?
        (activeAction.actorPageIndex >= 0 && activeAction.actorPageIndex < (int)actor.hand.size() ? &actor.hand[activeAction.actorPageIndex] : nullptr) :
        GetEquippedPage(actor);
    if (actorPage != nullptr && currentDiceIndex < (int)actorPage->dices.size())
    {
        clashTimer = 0.55f;
        return;
    }

    StartNextAction();
}

void BattleScene::DrawUnit(HDC hdc, const BattleUnit& unit, int x, int y)
{
    Rectangle(hdc, x, y, x + 260, y + 80);

    TextOut(hdc, x + 10, y + 10, unit.character.name.c_str(), (int)unit.character.name.length());

    std::wstring hpText = L"HP " + std::to_wstring(unit.hp) + L" / " + std::to_wstring(unit.maxHp);
    TextOut(hdc, x + 10, y + 35, hpText.c_str(), (int)hpText.length());

    std::wstring lightText = L"Light " + std::to_wstring(unit.light) + L" / " + std::to_wstring(unit.maxLight);
    TextOut(hdc, x + 10, y + 55, lightText.c_str(), (int)lightText.length());
}

void BattleScene::DrawUnitSprite(HDC hdc, const BattleUnit& unit)
{
    CImage* image = GetMotionImage(unit);
    if (image == nullptr || image->IsNull())
    {
        return;
    }

    const float scale = 0.6f;
    int width = (int)(image->GetWidth() * scale);
    int height = (int)(image->GetHeight() * scale);

    RECT dest{};
    dest.left = unit.position.x - width / 2;
    dest.top = unit.position.y - height;
    dest.right = dest.left + width;
    dest.bottom = dest.top + height;

    Renderer::DrawImage(hdc, image, dest);
}

bool BattleScene::BeginBattleCamera(HDC hdc)
{
    if (!isClashAnimating || isReturningToHome)
    {
        return false;
    }

    Vec2 focus = GetBattleCameraFocus();
    const float zoom = 1.28f;
    int oldMode = SetGraphicsMode(hdc, GM_ADVANCED);
    if (oldMode == 0)
    {
        return false;
    }

    XFORM transform{};
    transform.eM11 = zoom;
    transform.eM12 = 0.0f;
    transform.eM21 = 0.0f;
    transform.eM22 = zoom;
    transform.eDx = (float)focus.x - (float)focus.x * zoom;
    transform.eDy = (float)focus.y - (float)focus.y * zoom;

    if (!SetWorldTransform(hdc, &transform))
    {
        SetGraphicsMode(hdc, oldMode);
        return false;
    }

    return true;
}

void BattleScene::EndBattleCamera(HDC hdc, bool cameraApplied)
{
    if (!cameraApplied)
    {
        return;
    }

    ModifyWorldTransform(hdc, nullptr, MWT_IDENTITY);
    SetGraphicsMode(hdc, GM_COMPATIBLE);
}

Vec2 BattleScene::GetBattleCameraFocus() const
{
    if (activeActionValid)
    {
        const std::vector<BattleUnit>& actorUnits = activeAction.actorIsAlly ? allies : enemies;
        const std::vector<BattleUnit>& targetUnits = activeAction.actorIsAlly ? enemies : allies;
        if (activeAction.actorIndex >= 0 && activeAction.actorIndex < (int)actorUnits.size() &&
            activeAction.targetIndex >= 0 && activeAction.targetIndex < (int)targetUnits.size())
        {
            const BattleUnit& actor = actorUnits[activeAction.actorIndex];
            const BattleUnit& target = targetUnits[activeAction.targetIndex];
            return
            {
                (actor.position.x + target.position.x) / 2,
                (actor.position.y + target.position.y) / 2 - 120
            };
        }
    }

    return
    {
        (backgroundRect.left + backgroundRect.right) / 2,
        (backgroundRect.top + backgroundRect.bottom) / 2
    };
}

CImage* BattleScene::GetMotionImage(const BattleUnit& unit) const
{
    switch (unit.motion)
    {
    case BattleUnitMotion::Move:
        return unit.moveImage != nullptr ? unit.moveImage : unit.standingImage;
    case BattleUnitMotion::Slash:
        return unit.slashImage != nullptr ? unit.slashImage : unit.standingImage;
    case BattleUnitMotion::Penetrate:
        return unit.penetrateImage != nullptr ? unit.penetrateImage : unit.standingImage;
    case BattleUnitMotion::Hit:
        return unit.hitImage != nullptr ? unit.hitImage : unit.standingImage;
    case BattleUnitMotion::Guard:
        return unit.guardImage != nullptr ? unit.guardImage : unit.standingImage;
    case BattleUnitMotion::Evade:
        return unit.evadeImage != nullptr ? unit.evadeImage : unit.standingImage;
    case BattleUnitMotion::Damaged:
        return unit.damagedImage != nullptr ? unit.damagedImage : unit.standingImage;
    default:
        return unit.standingImage;
    }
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

void BattleScene::SetUnitMotion(BattleUnit& unit, BattleUnitMotion motion)
{
    unit.motion = motion;
}

void BattleScene::DrawClashOverlay(HDC hdc)
{
    if (!isClashAnimating || !activeActionValid)
    {
        return;
    }

    BattleUnit* actor = GetActionUnit(activeAction.actorIsAlly, activeAction.actorIndex);
    BattleUnit* target = GetActionUnit(!activeAction.actorIsAlly, activeAction.targetIndex);
    if (actor == nullptr || target == nullptr)
    {
        return;
    }

    int screenWidth = backgroundRect.right - backgroundRect.left;
    int screenHeight = backgroundRect.bottom - backgroundRect.top;
    HDC dimDC = CreateCompatibleDC(hdc);
    HBITMAP dimBitmap = CreateCompatibleBitmap(hdc, screenWidth, screenHeight);
    HBITMAP oldDimBitmap = (HBITMAP)SelectObject(dimDC, dimBitmap);
    HBRUSH dimBrush = CreateSolidBrush(RGB(0, 0, 0));
    RECT dimRect = { 0, 0, screenWidth, screenHeight };
    FillRect(dimDC, &dimRect, dimBrush);

    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 125;
    blend.AlphaFormat = 0;
    AlphaBlend(hdc, backgroundRect.left, backgroundRect.top, screenWidth, screenHeight,
        dimDC, 0, 0, screenWidth, screenHeight, blend);

    SelectObject(dimDC, oldDimBitmap);
    DeleteObject(dimBrush);
    DeleteObject(dimBitmap);
    DeleteDC(dimDC);

    HPEN focusPen = CreatePen(PS_SOLID, 2, RGB(80, 70, 55));
    HPEN oldFocusPen = (HPEN)SelectObject(hdc, focusPen);
    HBRUSH oldFocusBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    for (int i = 0; i < 4; ++i)
    {
        Rectangle(hdc,
            backgroundRect.left + 18 + i * 8,
            backgroundRect.top + 18 + i * 8,
            backgroundRect.right - 18 - i * 8,
            backgroundRect.bottom - 18 - i * 8);
    }
    SelectObject(hdc, oldFocusBrush);
    SelectObject(hdc, oldFocusPen);
    DeleteObject(focusPen);

    if (hasResolvedActionDice)
    {
        DrawImpactLines(hdc, *actor, *target);
        DrawDamagePopup(hdc, *target, lastDamage);
    }

    bool actorOnLeft = actor->position.x < target->position.x;
    DrawBattlePagePopup(hdc, *actor, lastActorPageName, lastActorRoll, lastActorFaceType, actorOnLeft);
    if (lastTargetRoll > 0)
    {
        DrawBattlePagePopup(hdc, *target, lastTargetPageName, lastTargetRoll, lastTargetFaceType, !actorOnLeft);
    }
}

void BattleScene::DrawBattlePagePopup(HDC hdc, const BattleUnit& unit, const std::wstring& pageName, int roll, DiceFaceType faceType, bool leftSide)
{
    if (pageName.empty())
    {
        return;
    }

    int width = 330;
    int height = 132;
    int x = unit.position.x + (leftSide ? -390 : 90);
    int y = unit.position.y - 335;
    RECT panel = { x, y, x + width, y + height };

    HBRUSH panelBrush = CreateSolidBrush(RGB(18, 13, 16));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, panelBrush);
    HPEN panelPen = CreatePen(PS_SOLID, 3, leftSide ? RGB(255, 70, 190) : RGB(255, 205, 90));
    HPEN oldPen = (HPEN)SelectObject(hdc, panelPen);
    Rectangle(hdc, panel.left, panel.top + 24, panel.right, panel.bottom);

    RECT ribbonRect = { panel.left + 28, panel.top, panel.right - 24, panel.top + 42 };
    HBRUSH ribbonBrush = CreateSolidBrush(leftSide ? RGB(50, 7, 45) : RGB(50, 34, 12));
    SelectObject(hdc, ribbonBrush);
    Rectangle(hdc, ribbonRect.left, ribbonRect.top, ribbonRect.right, ribbonRect.bottom);
    DeleteObject(ribbonBrush);

    RECT titleRect = { ribbonRect.left + 12, ribbonRect.top + 4, ribbonRect.right - 12, ribbonRect.bottom - 2 };
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 230, 170));
    DrawText(hdc, pageName.c_str(), -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT artRect = { panel.left + 78, panel.top + 48, panel.right - 26, panel.bottom - 10 };
    if (cardImage != nullptr && !cardImage->IsNull())
    {
        Renderer::DrawImage(hdc, cardImage, artRect);
    }
    else
    {
        Rectangle(hdc, artRect.left, artRect.top, artRect.right, artRect.bottom);
    }

    if (roll > 0)
    {
        RECT diceRect = { panel.left - 12, panel.top + 34, panel.left + 82, panel.top + 128 };
        HBRUSH diceBrush = CreateSolidBrush(RGB(15, 35, 45));
        SelectObject(hdc, diceBrush);
        Ellipse(hdc, diceRect.left, diceRect.top, diceRect.right, diceRect.bottom);
        DeleteObject(diceBrush);

        std::wstring rollText = std::to_wstring(roll);
        SetTextColor(hdc, RGB(80, 255, 245));
        DrawText(hdc, rollText.c_str(), -1, &diceRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT iconRect = { diceRect.right - 8, diceRect.bottom - 34, diceRect.right + 30, diceRect.bottom + 4 };
        DrawFaceIcon(hdc, faceType, iconRect);
    }

    SetTextColor(hdc, RGB(0, 0, 0));
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(panelPen);
    DeleteObject(panelBrush);
}

void BattleScene::DrawFaceIcon(HDC hdc, DiceFaceType faceType, const RECT& rect)
{
    CImage* icon = GetFaceIcon(faceType);
    if (icon == nullptr || icon->IsNull())
    {
        return;
    }

    Renderer::DrawImage(hdc, icon, rect);
}

CImage* BattleScene::GetFaceIcon(DiceFaceType faceType) const
{
    switch (faceType)
    {
    case DiceFaceType::Slash:
        return resourceManager->GetImage(L"icon.slash");
    case DiceFaceType::Penetrate:
        return resourceManager->GetImage(L"icon.penetrate");
    case DiceFaceType::Hit:
        return resourceManager->GetImage(L"icon.hit");
    case DiceFaceType::Block:
        return resourceManager->GetImage(L"icon.guard");
    case DiceFaceType::Evade:
        return resourceManager->GetImage(L"icon.evade");
    default:
        return nullptr;
    }
}

void BattleScene::DrawDamagePopup(HDC hdc, const BattleUnit& unit, int damage)
{
    if (damage <= 0)
    {
        return;
    }

    RECT textRect = { unit.position.x - 80, unit.position.y - 260, unit.position.x + 120, unit.position.y - 170 };
    std::wstring damageText = std::to_wstring(damage);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 40, 35));
    DrawText(hdc, damageText.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(0, 0, 0));
}

void BattleScene::DrawImpactLines(HDC hdc, const BattleUnit& actor, const BattleUnit& target)
{
    if (lastDamage <= 0)
    {
        return;
    }

    HPEN slashPen = CreatePen(PS_SOLID, 8, RGB(240, 240, 240));
    HPEN oldPen = (HPEN)SelectObject(hdc, slashPen);
    int dir = actor.position.x < target.position.x ? 1 : -1;
    MoveToEx(hdc, target.position.x - dir * 120, target.position.y - 140, nullptr);
    LineTo(hdc, target.position.x + dir * 90, target.position.y - 70);
    MoveToEx(hdc, target.position.x - dir * 80, target.position.y - 90, nullptr);
    LineTo(hdc, target.position.x + dir * 110, target.position.y - 30);
    SelectObject(hdc, oldPen);
    DeleteObject(slashPen);
}

bool BattleScene::IsDefenceDice(const BattleDice& dice) const
{
    return dice.skillType == SkillType::Defence ||
        dice.faceType == DiceFaceType::Block ||
        dice.faceType == DiceFaceType::Evade;
}

bool BattleScene::ResolveCurrentActionDice(BattleUnit& actor, BattleUnit& target)
{
    BattlePage* actorPage = activeAction.actorIsAlly ?
        (activeAction.actorPageIndex >= 0 && activeAction.actorPageIndex < (int)actor.hand.size() ? &actor.hand[activeAction.actorPageIndex] : nullptr) :
        GetEquippedPage(actor);
    if (actorPage == nullptr || currentDiceIndex >= (int)actorPage->dices.size())
    {
        return false;
    }

    const BattleDice& actorDice = actorPage->dices[currentDiceIndex];
    lastActorPageName = actorPage->name;
    lastActorFaceType = actorDice.faceType;

    BattlePage* targetPage = nullptr;
    if (activeAction.isClash)
    {
        targetPage = !activeAction.actorIsAlly ?
            (activeAction.targetPageIndex >= 0 && activeAction.targetPageIndex < (int)target.hand.size() ? &target.hand[activeAction.targetPageIndex] : nullptr) :
            GetEquippedPage(target);
    }
    if (targetPage != nullptr)
    {
        lastTargetPageName = targetPage->name;
    }

    if (targetPage == nullptr || currentDiceIndex >= (int)targetPage->dices.size())
    {
        if (IsDefenceDice(actorDice))
        {
            battleLog = L"One-sided defence skipped.";
            SetUnitMotion(actor, GetDefenceMotion(actorDice.faceType));
            SetUnitMotion(target, BattleUnitMotion::Standing);
            return true;
        }

        int actorRoll = actorDice.Roll();
        lastActorRoll = actorRoll;
        lastTargetRoll = 0;
        SetUnitMotion(actor, GetAttackMotion(actorDice.faceType));
        SetUnitMotion(target, BattleUnitMotion::Damaged);
        int damage = ApplyHpResistance(actorRoll, actorDice.faceType, target);
        lastDamage = damage;
        target.TakeDamage(damage);
        battleLog = L"One-sided attack: " + std::to_wstring(actorRoll);
        return true;
    }

    const BattleDice& targetDice = targetPage->dices[currentDiceIndex];
    lastTargetFaceType = targetDice.faceType;
    int actorRoll = actorDice.Roll();
    int targetRoll = targetDice.Roll();
    lastActorRoll = actorRoll;
    lastTargetRoll = targetRoll;
    lastDamage = 0;
    bool actorDefence = IsDefenceDice(actorDice);
    bool targetDefence = IsDefenceDice(targetDice);

    if (actorRoll > targetRoll)
    {
        if (actorDefence)
        {
            SetUnitMotion(target, GetAttackMotion(targetDice.faceType));
            SetUnitMotion(actor, GetDefenceMotion(actorDice.faceType));
            battleLog = L"Defence wins: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
        }
        else
        {
            SetUnitMotion(actor, GetAttackMotion(actorDice.faceType));
            SetUnitMotion(target, targetDefence ? GetDefenceMotion(targetDice.faceType) : BattleUnitMotion::Damaged);
            int damage = ApplyHpResistance(actorRoll - targetRoll, actorDice.faceType, target);
            lastDamage = damage;
            target.TakeDamage(damage);
            battleLog = L"Attack wins: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
        }
    }
    else if (actorRoll < targetRoll)
    {
        if (targetDefence)
        {
            SetUnitMotion(actor, GetAttackMotion(actorDice.faceType));
            SetUnitMotion(target, GetDefenceMotion(targetDice.faceType));
            battleLog = L"Defence wins: " + std::to_wstring(targetRoll) + L" vs " + std::to_wstring(actorRoll);
        }
        else if (actorDefence)
        {
            SetUnitMotion(target, GetAttackMotion(targetDice.faceType));
            SetUnitMotion(actor, GetDefenceMotion(actorDice.faceType));
            battleLog = L"Defence loses: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
        }
        else
        {
            SetUnitMotion(target, GetAttackMotion(targetDice.faceType));
            SetUnitMotion(actor, BattleUnitMotion::Damaged);
            int damage = ApplyHpResistance(targetRoll - actorRoll, targetDice.faceType, actor);
            lastDamage = damage;
            actor.TakeDamage(damage);
            battleLog = L"Attack loses: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
        }
    }
    else
    {
        SetUnitMotion(actor, actorDefence ? GetDefenceMotion(actorDice.faceType) : GetAttackMotion(actorDice.faceType));
        SetUnitMotion(target, targetDefence ? GetDefenceMotion(targetDice.faceType) : GetAttackMotion(targetDice.faceType));
        battleLog = L"Draw: " + std::to_wstring(actorRoll) + L" vs " + std::to_wstring(targetRoll);
    }

    return true;
}

void BattleScene::DrawSpeedDice(HDC hdc, const BattleUnit& unit)
{
    if (unit.speedDice <= 0)
    {
        return;
    }

    const int diceSize = 68;
    Vec2 center = GetSpeedDiceCenter(unit);
    RECT dest{};
    dest.left = center.x - diceSize / 2;
    dest.top = center.y - diceSize / 2;
    dest.right = dest.left + diceSize;
    dest.bottom = dest.top + diceSize;

    if (diceImage != nullptr && !diceImage->IsNull())
    {
        Renderer::DrawImage(hdc, diceImage, dest);
    }
    else
    {
        Ellipse(hdc, dest.left, dest.top, dest.right, dest.bottom);
    }

    if (unit.character.team == Team::Enemy)
    {
        HPEN glowPen = CreatePen(PS_SOLID, 6, RGB(255, 70, 190));
        HPEN oldPen = (HPEN)SelectObject(hdc, glowPen);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Ellipse(hdc, dest.left - 4, dest.top - 4, dest.right + 4, dest.bottom + 4);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(glowPen);
    }

    std::wstring speedText = std::to_wstring(unit.speedDice);
    SetBkMode(hdc, TRANSPARENT);
    TextOut(hdc, dest.left + 28, dest.top + 24, speedText.c_str(), (int)speedText.length());

    if (unit.character.team == Team::Enemy && unit.equippedPageIndex >= 0 && unit.equippedPageIndex < (int)unit.hand.size())
    {
        RECT pageRect = { dest.left - 70, dest.bottom + 4, dest.right + 70, dest.bottom + 34 };
        SetTextColor(hdc, RGB(255, 120, 210));
        DrawText(hdc, unit.hand[unit.equippedPageIndex].name.c_str(), -1, &pageRect, DT_CENTER | DT_WORDBREAK);
        SetTextColor(hdc, RGB(0, 0, 0));

        if (!unit.hand[unit.equippedPageIndex].dices.empty())
        {
            RECT iconRect = { dest.right - 8, dest.bottom - 6, dest.right + 28, dest.bottom + 30 };
            DrawFaceIcon(hdc, unit.hand[unit.equippedPageIndex].dices[0].faceType, iconRect);
        }
    }
}

void BattleScene::DrawHand(HDC hdc, const BattleUnit& unit)
{
    int cardWidth = 132;
    int cardHeight = 198;
    int cardGap = -12;
    int maxHandWidth = 820;
    if ((int)unit.hand.size() > 1)
    {
        int neededWidth = (int)unit.hand.size() * cardWidth + ((int)unit.hand.size() - 1) * cardGap;
        if (neededWidth > maxHandWidth)
        {
            cardGap = (maxHandWidth - (int)unit.hand.size() * cardWidth) / ((int)unit.hand.size() - 1);
        }
    }
    int totalWidth = (int)unit.hand.size() * cardWidth + ((int)unit.hand.size() - 1) * cardGap;
    int startX = (backgroundRect.right - totalWidth) / 2;
    int startY = backgroundRect.bottom - cardHeight - 18;

    for (int i = 0; i < (int)unit.hand.size(); ++i)
    {
        int x = startX + i * (cardWidth + cardGap);
        int y = startY;

        if (i % 2 == 1)
        {
            y += 10;
        }

        DrawBattlePageCard(hdc, unit.hand[i], x, y, i);
    }
}

bool BattleScene::TrySelectCard(int x, int y)
{
    if (allies.empty())
    {
        return false;
    }

    const BattleUnit& unit = allies[0];
    int cardWidth = 132;
    int cardHeight = 198;
    int cardGap = -12;
    int maxHandWidth = 820;
    if ((int)unit.hand.size() > 1)
    {
        int neededWidth = (int)unit.hand.size() * cardWidth + ((int)unit.hand.size() - 1) * cardGap;
        if (neededWidth > maxHandWidth)
        {
            cardGap = (maxHandWidth - (int)unit.hand.size() * cardWidth) / ((int)unit.hand.size() - 1);
        }
    }

    int totalWidth = (int)unit.hand.size() * cardWidth + ((int)unit.hand.size() - 1) * cardGap;
    int startX = (backgroundRect.right - totalWidth) / 2;
    int startY = backgroundRect.bottom - cardHeight - 18;

    for (int i = (int)unit.hand.size() - 1; i >= 0; --i)
    {
        int cardX = startX + i * (cardWidth + cardGap);
        int cardY = startY;
        if (i % 2 == 1)
        {
            cardY += 10;
        }

        if (x >= cardX && x <= cardX + cardWidth && y >= cardY && y <= cardY + cardHeight)
        {
            selectedCardIndex = i;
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

            battleLog = L"Select target.";
            return true;
        }
    }

    return false;
}

bool BattleScene::TrySelectTargetDice(int x, int y)
{
    selectedTargetEnemyIndex = HitTestEnemySpeedDice(x, y);
    if (selectedTargetEnemyIndex < 0)
    {
        battleLog = L"Select enemy speed dice.";
        return false;
    }

    arrowEnd = GetSpeedDiceCenter(enemies[selectedTargetEnemyIndex]);
    isTargetLocked = true;
    return true;
}

int BattleScene::HitTestEnemySpeedDice(int x, int y) const
{
    const int diceSize = 68;
    const int radius = diceSize / 2;
    for (int i = 0; i < (int)enemies.size(); ++i)
    {
        if (enemies[i].IsDead() || enemies[i].speedDice <= 0)
        {
            continue;
        }

        Vec2 center = GetSpeedDiceCenter(enemies[i]);
        int dx = x - center.x;
        int dy = y - center.y;
        if (dx * dx + dy * dy <= radius * radius)
        {
            return i;
        }
    }

    return -1;
}

Vec2 BattleScene::GetSpeedDiceCenter(const BattleUnit& unit) const
{
    return
    {
        unit.position.x + unit.speedDiceOffset.x,
        unit.position.y + unit.speedDiceOffset.y
    };
}

Vec2 BattleScene::GetPlayerSpeedDiceCenter() const
{
    if (!allies.empty() && allies[0].speedDice > 0)
    {
        return GetSpeedDiceCenter(allies[0]);
    }

    if (!allies.empty())
    {
        return { allies[0].position.x, allies[0].position.y - 330 };
    }

    return { 0, 0 };
}

void BattleScene::DrawBattlePageCard(HDC hdc, const BattlePage& page, int x, int y, int index)
{
    (void)index;

    const int cardWidth = 132;
    const int cardHeight = 198;
    RECT cardRect = { x, y, x + cardWidth, y + cardHeight };
    HBRUSH oldBrush = nullptr;
    if (cardImage != nullptr && !cardImage->IsNull())
    {
        Renderer::DrawImage(hdc, cardImage, cardRect);
    }
    else
    {
        HBRUSH cardBrush = CreateSolidBrush(RGB(230, 230, 230));
        oldBrush = (HBRUSH)SelectObject(hdc, cardBrush);
        Rectangle(hdc, cardRect.left, cardRect.top, cardRect.right, cardRect.bottom);
        SelectObject(hdc, oldBrush);
        DeleteObject(cardBrush);
    }

    RECT costRect = { x + 10, y + 6, x + 36, y + 32 };
    HBRUSH costBrush = CreateSolidBrush(RGB(40, 80, 180));
    oldBrush = (HBRUSH)SelectObject(hdc, costBrush);
    Ellipse(hdc, costRect.left, costRect.top, costRect.right, costRect.bottom);
    SelectObject(hdc, oldBrush);
    DeleteObject(costBrush);

    SetBkMode(hdc, TRANSPARENT);

    std::wstring costText = std::to_wstring(page.cost);
    TextOut(hdc, x + 19, y + 9, costText.c_str(), (int)costText.length());

    RECT nameRect = { x + 12, y + 36, x + cardWidth - 10, y + 72 };
    DrawText(hdc, page.name.c_str(), (int)page.name.length(), &nameRect, DT_CENTER | DT_WORDBREAK);

    std::wstring diceText = L"Dice: " + std::to_wstring((int)page.dices.size());
    TextOut(hdc, x + 14, y + cardHeight - 34, diceText.c_str(), (int)diceText.length());
}

void BattleScene::DrawClashButton(HDC hdc)
{
    HBRUSH buttonBrush = CreateSolidBrush(RGB(45, 22, 22));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, buttonBrush);
    HPEN buttonPen = CreatePen(PS_SOLID, 2, RGB(230, 190, 80));
    HPEN oldPen = (HPEN)SelectObject(hdc, buttonPen);

    Rectangle(hdc, clashButtonRect.left, clashButtonRect.top, clashButtonRect.right, clashButtonRect.bottom);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 230, 140));
    DrawText(hdc, L"\uD569 \uC2DC\uC791", -1, &clashButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(0, 0, 0));

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(buttonPen);
    DeleteObject(buttonBrush);
}

bool BattleScene::IsPointInRect(int x, int y, const RECT& rect) const
{
    return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
}

void BattleScene::DrawTargetArrow(HDC hdc)
{
    if (!isTargeting)
    {
        return;
    }

    DrawArrow(hdc, arrowStart, arrowEnd, RGB(255, 30, 30), RGB(120, 0, 0));
}

void BattleScene::DrawArrow(HDC hdc, const Vec2& start, const Vec2& end, COLORREF color, COLORREF glowColor)
{
    int direction = end.x >= start.x ? 1 : -1;
    int controlOffsetX = 220 * direction;
    int archHeight = 130;

    POINT curve[4] =
    {
        { start.x, start.y },
        { start.x + controlOffsetX, start.y - archHeight },
        { end.x - controlOffsetX, end.y - archHeight },
        { end.x, end.y },
    };

    HPEN glowPen = CreatePen(PS_SOLID, 14, glowColor);
    HPEN arrowPen = CreatePen(PS_SOLID, 5, color);
    HPEN oldPen = (HPEN)SelectObject(hdc, glowPen);
    PolyBezier(hdc, curve, 4);
    SelectObject(hdc, arrowPen);
    PolyBezier(hdc, curve, 4);

    float angle = std::atan2((float)(end.y - curve[2].y), (float)(end.x - curve[2].x));
    float leftAngle = angle + 2.55f;
    float rightAngle = angle - 2.55f;
    const int headLength = 34;

    POINT head[3] =
    {
        { end.x, end.y },
        { end.x + (int)(std::cos(leftAngle) * headLength), end.y + (int)(std::sin(leftAngle) * headLength) },
        { end.x + (int)(std::cos(rightAngle) * headLength), end.y + (int)(std::sin(rightAngle) * headLength) },
    };

    HBRUSH headBrush = CreateSolidBrush(color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, headBrush);
    Polygon(hdc, head, 3);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(headBrush);
    DeleteObject(arrowPen);
    DeleteObject(glowPen);
}

bool BattleScene::TryShowEnemyIntent(int x, int y)
{
    int enemyIndex = HitTestEnemySpeedDice(x, y);
    if (enemyIndex < 0 || enemyIndex >= (int)enemies.size())
    {
        return false;
    }

    BattleUnit& enemy = enemies[enemyIndex];
    if (enemy.targetUnitIndex < 0 || enemy.targetUnitIndex >= (int)allies.size())
    {
        return false;
    }

    isEnemyIntentVisible = true;
    visibleEnemyIntentIndex = enemyIndex;
    enemyIntentArrowStart = GetSpeedDiceCenter(enemy);
    enemyIntentArrowEnd = GetSpeedDiceCenter(allies[enemy.targetUnitIndex]);
    if (enemy.equippedPageIndex >= 0 && enemy.equippedPageIndex < (int)enemy.hand.size())
    {
        battleLog = enemy.character.name + L" targets " + allies[enemy.targetUnitIndex].character.name +
            L" with " + enemy.hand[enemy.equippedPageIndex].name;
    }
    else
    {
        battleLog = enemy.character.name + L" targets " + allies[enemy.targetUnitIndex].character.name;
    }
    return true;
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

BattlePage BattleScene::CreateBattlePage(const SkillData& skillData)
{
    BattlePage page(skillData.id, skillData.name, skillData.cost);

    for (const DiceData& diceData : skillData.dices)
    {
        page.AddDice(BattleDice(diceData.skillType, diceData.faceType, DiceType::Normal, diceData.minDice, diceData.maxDice));
    }

    return page;
}

int BattleScene::ApplyHpResistance(int damage, DiceFaceType faceType, const BattleUnit& target) const
{
    ResistanceLevel resistance = GetHpResistance(faceType, target);
    float multiplier = 1.0f;

    switch (resistance)
    {
    case ResistanceLevel::Fatal:
        multiplier = 2.0f;
        break;
    case ResistanceLevel::Weak:
        multiplier = 1.5f;
        break;
    case ResistanceLevel::Normal:
        multiplier = 1.0f;
        break;
    case ResistanceLevel::Endure:
        multiplier = 0.5f;
        break;
    case ResistanceLevel::Ineffective:
        multiplier = 0.25f;
        break;
    }

    int adjustedDamage = (int)(damage * multiplier);
    if (damage > 0 && adjustedDamage < 1)
    {
        adjustedDamage = 1;
    }

    return adjustedDamage;
}

ResistanceLevel BattleScene::GetHpResistance(DiceFaceType faceType, const BattleUnit& target) const
{
    const AttackResistanceData& hpResistance = target.character.corePage.resistance.hp;

    switch (faceType)
    {
    case DiceFaceType::Slash:
        return hpResistance.slash;
    case DiceFaceType::Penetrate:
        return hpResistance.penetrate;
    case DiceFaceType::Hit:
        return hpResistance.hit;
    default:
        return ResistanceLevel::Normal;
    }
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
