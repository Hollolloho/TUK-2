#pragma once

#include "CharacterData.h"
#include "BattlePage.h"

enum class BattleUnitMotion
{
    Standing,
    Move,
    Slash,
    Penetrate,
    Hit,
    Guard,
    Evade,
    Damaged
};

struct BattleUnit
{
    CharacterData character;

    int hp = 0;
    int maxHp = 0;
    int stagger = 0;
    int maxStagger = 0;
    int light = 0;
    int maxLight = 0;
    int speed = 0;
    int speedDice = 0;
    int equippedPageIndex = -1;
    int targetUnitIndex = -1;
    bool isAlive = true;
    Vec2 position{};
    Vec2 homePosition{};
    Vec2 targetPosition{};
    Vec2 speedDiceOffset{};
    CImage* standingImage = nullptr;
    CImage* moveImage = nullptr;
    CImage* slashImage = nullptr;
    CImage* penetrateImage = nullptr;
    CImage* hitImage = nullptr;
    CImage* guardImage = nullptr;
    CImage* evadeImage = nullptr;
    CImage* damagedImage = nullptr;
    BattleUnitMotion motion = BattleUnitMotion::Standing;

    std::vector<BattlePage> hand;

    void InitFromCharacter(const CharacterData& characterData);
    void TakeDamage(int damage);
    void RecoverLight(int amount);
    void AddMaxLight(int amount);
    void AddPageToHand(const BattlePage& page);

    bool IsDead() const;
    bool IsStaggered() const;
};
