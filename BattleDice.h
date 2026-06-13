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
    std::wstring effectText = L"";

    BattleDice() = default;
    BattleDice(SkillType skillType, DiceFaceType faceType, DiceType diceType, int minValue, int maxValue);

    int Roll() const;
    bool IsDefence() const;
    bool IsCounter() const;
    bool IsBlock() const;
    bool IsEvade() const;
};
