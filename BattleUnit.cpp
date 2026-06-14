#include "BattleUnit.h"

#include <algorithm>
#include <random>

namespace
{
    ResistanceLevel GetResistanceForFace(
        DiceFaceType faceType,
        const AttackResistanceData& resistance)
    {
        switch (faceType)
        {
        case DiceFaceType::Slash: return resistance.slash;
        case DiceFaceType::Penetrate: return resistance.penetrate;
        case DiceFaceType::Hit: return resistance.hit;
        default: return ResistanceLevel::Normal;
        }
    }

    int ApplyResistance(
        int damage,
        ResistanceLevel resistance,
        const std::vector<StatusEffect>& statuses)
    {
        float multiplier = 1.0f;
        switch (resistance)
        {
        case ResistanceLevel::Fatal: multiplier = 2.0f; break;
        case ResistanceLevel::Weak: multiplier = 1.5f; break;
        case ResistanceLevel::Normal: multiplier = 1.0f; break;
        case ResistanceLevel::Endure: multiplier = 0.5f; break;
        case ResistanceLevel::Ineffective: multiplier = 0.25f; break;
        }

        int baseDamage = damage;
        for (const StatusEffect& status : statuses)
        {
            if (status.type == StatusEffectType::Protection)
            {
                baseDamage -= status.stack;
            }
            else if (status.type == StatusEffectType::Vulnerable)
            {
                baseDamage += status.stack;
            }
        }
        baseDamage = (std::max)(0, baseDamage);

        int adjustedDamage = static_cast<int>(baseDamage * multiplier);
        return damage > 0 && baseDamage > 0
            ? (std::max)(1, adjustedDamage)
            : adjustedDamage;
    }
}

void SpeedDiceSlot::ClearAssignment()
{
    battlePageId = -1;
    handPageIndex = -1;
    equippedPage = BattlePage();
    targetUnitIndex = -1;
    targetDiceIndex = -1;
    hasPage = false;
    hasTarget = false;
    isEnemyIntent = false;
    resolved = false;
}

void BattleUnit::InitFromCharacter(const CharacterData& characterData)
{
    character = characterData;
    enemyId = 0;
    baseSpeedDiceCount = 1;
    blackSilenceUseStack = 0;
    pendingStrength = 0;
    pendingEndurance = 0;
    pendingBleed = 0;
    pendingVulnerable = 0;
    reverseScaleTriggeredThisScene = false;
    usedBlackSilencePageIds.clear();
    maxHp = character.corePage.maxHp;
    hp = maxHp;
    maxStagger = character.corePage.maxStagger;
    stagger = maxStagger;
    maxLight = 3;
    light = maxLight;
    emotionLevel = 0;
    emotionCoins = 0;
    maxEmotionLevel = 5;
    staggeredTurns = 0;
    speed = character.corePage.speedMin;
    speedDice = 0;
    equippedPageIndex = -1;
    targetUnitIndex = -1;
    isAlive = true;
    isDeathAnimating = false;
    isDeathVisualRemoved = false;
    flipHorizontal = false;
    deathTimer = 0.0f;
    hand.clear();
    drawPile.clear();
    discardPile.clear();
    speedDiceSlots.clear();
    storedDefenceDices.clear();
    storedDefencePage = BattlePage();
    storedCounterDices.clear();
    storedCounterPage = BattlePage();
    statuses.clear();
    currentBuffs.clear();
    nextBuffs.clear();
}

void BattleUnit::TakeDamage(int damage)
{
    if (cheatInvincible)
    {
        return;
    }
    int fixedDamage = damage > 0 ? damage : 0;
    hp -= fixedDamage;
    if (hp < 0)
    {
        hp = 0;
    }
    if (hp <= 0 && isAlive)
    {
        isAlive = false;
        isDeathAnimating = true;
        isDeathVisualRemoved = false;
        deathTimer = 0.0f;
        motion = BattleUnitMotion::Damaged;
    }
}

void BattleUnit::TakeStaggerDamage(int damage)
{
    int fixedDamage = damage > 0 ? damage : 0;
    bool wasStaggered = IsStaggered();
    stagger -= fixedDamage;
    if (stagger < 0)
    {
        stagger = 0;
    }
    if (!wasStaggered && IsStaggered())
    {
        // Break turn plus following full turn pass before recovery.
        staggeredTurns = 2;
        speed = 0;
        speedDice = 0;
        for (SpeedDiceSlot& slot : speedDiceSlots)
        {
            if (slot.hasPage && slot.equippedPage.id > 0)
            {
                discardPile.push_back(slot.equippedPage);
            }
            slot.ClearAssignment();
            slot.speedValue = 0;
            slot.resolved = true;
        }
        storedDefenceDices.clear();
        storedDefencePage = BattlePage();
        storedCounterDices.clear();
        storedCounterPage = BattlePage();
        motion = BattleUnitMotion::Damaged;
    }
}

void BattleUnit::RecoverStagger(int amount)
{
    int fixedAmount = amount > 0 ? amount : 0;
    stagger += fixedAmount;
    if (stagger > maxStagger)
    {
        stagger = maxStagger;
    }
}

void BattleUnit::RecoverLight(int amount)
{
    int fixedAmount = amount > 0 ? amount : 0;
    light += fixedAmount;
    if (light > maxLight)
    {
        light = maxLight;
    }
}

void BattleUnit::AddMaxLight(int amount)
{
    maxLight += amount;
    if (maxLight < 0)
    {
        maxLight = 0;
    }
    if (light > maxLight)
    {
        light = maxLight;
    }
}

void BattleUnit::AddPageToDeck(const BattlePage& page)
{
    drawPile.push_back(page);
}

void BattleUnit::DrawPage()
{
    if (drawPile.empty())
    {
        if (discardPile.empty())
        {
            return;
        }

        drawPile.swap(discardPile);
        static std::random_device randomDevice;
        static std::mt19937 generator(randomDevice());
        std::shuffle(drawPile.begin(), drawPile.end(), generator);
    }

    hand.push_back(drawPile.back());
    drawPile.pop_back();
}

void BattleUnit::DrawPages(int count)
{
    for (int i = 0; i < count; ++i)
    {
        DrawPage();
    }
}

void BattleUnit::RecycleUsedPages()
{
    if (discardPile.empty())
    {
        return;
    }

    drawPile.insert(drawPile.end(), discardPile.begin(), discardPile.end());
    discardPile.clear();

    static std::mt19937 generator(std::random_device{}());
    std::shuffle(drawPile.begin(), drawPile.end(), generator);
}

void BattleUnit::AddNextBuff(StatusEffectType type, int amount, int duration)
{
    if (amount <= 0)
    {
        return;
    }
    for (StatusEffect& status : nextBuffs)
    {
        if (status.type == type)
        {
            status.stack += amount;
            status.duration = (std::max)(status.duration, duration);
            return;
        }
    }
    nextBuffs.push_back({ type, amount, duration });
}

void BattleUnit::PromoteNextBuffs()
{
    currentBuffs = nextBuffs;
    nextBuffs.clear();

    for (const StatusEffect& incoming : currentBuffs)
    {
        bool merged = false;
        for (StatusEffect& status : statuses)
        {
            if (status.type == incoming.type)
            {
                status.stack += incoming.stack;
                status.duration = (std::max)(status.duration, incoming.duration);
                merged = true;
                break;
            }
        }
        if (!merged)
        {
            statuses.push_back(incoming);
        }
    }
}

void BattleUnit::ClearCurrentBuffs()
{
    for (const StatusEffect& current : currentBuffs)
    {
        for (StatusEffect& status : statuses)
        {
            if (status.type == current.type)
            {
                status.stack = (std::max)(0, status.stack - current.stack);
            }
        }
    }
    statuses.erase(
        std::remove_if(
            statuses.begin(),
            statuses.end(),
            [](const StatusEffect& status)
            {
                return status.stack <= 0;
            }),
        statuses.end());
    currentBuffs.clear();
}

void BattleUnit::SpendPageFromHand(int handIndex)
{
    if (handIndex < 0 || handIndex >= (int)hand.size())
    {
        return;
    }

    discardPile.push_back(hand[handIndex]);
    hand.erase(hand.begin() + handIndex);
}

void BattleUnit::AddEmotionCoins(int amount)
{
    int fixedAmount = amount > 0 ? amount : 0;
    emotionCoins += fixedAmount;
}

bool BattleUnit::TryLevelUpEmotion()
{
    static const int thresholds[5] = { 3, 3, 5, 7, 9 };
    bool leveledUp = false;
    while (emotionLevel < maxEmotionLevel && emotionLevel < 5 && emotionCoins >= thresholds[emotionLevel])
    {
        emotionCoins -= thresholds[emotionLevel];
        ++emotionLevel;
        AddMaxLight(1);
        light = maxLight;
        leveledUp = true;
    }

    return leveledUp;
}

void BattleUnit::UpdateDeathAnimation(float deltaTime)
{
    if (!isDeathAnimating)
    {
        return;
    }

    deathTimer += deltaTime;
    if (deathTimer >= 0.72f)
    {
        isDeathAnimating = false;
        isDeathVisualRemoved = true;
    }
}

void BattleUnit::StoreDefenceDice(const BattlePage& page, int startIndex)
{
    BattlePage storedPage = page.DefenceDiceFrom(startIndex);
    if (storedPage.dices.empty())
    {
        return;
    }

    storedDefenceDices.insert(
        storedDefenceDices.end(),
        storedPage.dices.begin(),
        storedPage.dices.end());
    if (storedDefencePage.name.empty())
    {
        storedDefencePage = storedPage;
    }
    else
    {
        storedDefencePage.dices.insert(
            storedDefencePage.dices.end(),
            storedPage.dices.begin(),
            storedPage.dices.end());
    }
}

void BattleUnit::StoreCounterDice(const BattlePage& page)
{
    BattlePage counterPage = page.CounterDiceOnly();
    if (counterPage.dices.empty())
    {
        return;
    }

    storedCounterDices.insert(
        storedCounterDices.end(),
        counterPage.dices.begin(),
        counterPage.dices.end());
    if (storedCounterPage.name.empty())
    {
        storedCounterPage = counterPage;
    }
    else
    {
        storedCounterPage.dices.insert(
            storedCounterPage.dices.end(),
            counterPage.dices.begin(),
            counterPage.dices.end());
    }
}

void BattleUnit::CancelAssignedPage(int slotIndex, bool returnToHand)
{
    if (slotIndex < 0 || slotIndex >= static_cast<int>(speedDiceSlots.size()))
    {
        return;
    }

    SpeedDiceSlot& slot = speedDiceSlots[slotIndex];
    if (returnToHand && slot.hasPage && slot.equippedPage.id > 0)
    {
        hand.push_back(slot.equippedPage);
    }
    slot.ClearAssignment();
}

ResistanceLevel BattleUnit::GetHpResistance(DiceFaceType faceType) const
{
    return IsStaggered()
        ? ResistanceLevel::Fatal
        : GetResistanceForFace(faceType, character.corePage.resistance.hp);
}

ResistanceLevel BattleUnit::GetStaggerResistance(DiceFaceType faceType) const
{
    return IsStaggered()
        ? ResistanceLevel::Fatal
        : GetResistanceForFace(faceType, character.corePage.resistance.stagger);
}

int BattleUnit::ApplyHpResistance(int damage, DiceFaceType faceType) const
{
    return ApplyResistance(damage, GetHpResistance(faceType), statuses);
}

int BattleUnit::ApplyStaggerResistance(int damage, DiceFaceType faceType) const
{
    return ApplyResistance(damage, GetStaggerResistance(faceType), statuses);
}

bool BattleUnit::IsDead() const
{
    return !isAlive || hp <= 0;
}

bool BattleUnit::IsVisibleOnField() const
{
    return !isDeathVisualRemoved;
}

bool BattleUnit::IsStaggered() const
{
    return stagger <= 0 || staggeredTurns > 0;
}
