#pragma once

#include "SkillData.h"

enum class DiceType
{
    Normal,
    Ranged,
    Area,
    Special,
    Counter
};

struct BattleDice
{
    SkillType skillType = SkillType::Attack;
    DiceFaceType faceType = DiceFaceType::Slash;
    DiceType diceType = DiceType::Normal;
    int minValue = 0;
    int maxValue = 0;

    BattleDice() = default;
    BattleDice(SkillType skillType, DiceFaceType faceType, DiceType diceType, int minValue, int maxValue);

    int Roll() const;
};
