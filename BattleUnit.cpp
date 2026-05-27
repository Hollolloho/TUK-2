#include "BattleUnit.h"

void BattleUnit::InitFromCharacter(const CharacterData& characterData)
{
    character = characterData;
    maxHp = character.corePage.maxHp;
    hp = maxHp;
    maxStagger = character.corePage.maxStagger;
    stagger = maxStagger;
    maxLight = 3;
    light = maxLight;
    speed = character.corePage.speedMin;
    speedDice = 0;
    equippedPageIndex = -1;
    targetUnitIndex = -1;
    isAlive = true;
    hand.clear();
}

void BattleUnit::TakeDamage(int damage)
{
    int fixedDamage = damage > 0 ? damage : 0;
    hp -= fixedDamage;
    if (hp < 0)
    {   
        hp = 0;
    }
    isAlive = hp > 0;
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

void BattleUnit::AddPageToHand(const BattlePage& page)
{
    hand.push_back(page);
}

bool BattleUnit::IsDead() const
{
    return !isAlive || hp <= 0;
}

bool BattleUnit::IsStaggered() const
{
    return stagger <= 0;
}
