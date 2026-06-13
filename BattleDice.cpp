#include "BattleDice.h"

#include <random>

BattleDice::BattleDice(SkillType skillType, DiceFaceType faceType, DiceType diceType, int minValue, int maxValue)
    : skillType(skillType), faceType(faceType), diceType(diceType), minValue(minValue), maxValue(maxValue)
{
}

int BattleDice::Roll() const
{
    int low = minValue < maxValue ? minValue : maxValue;
    int high = minValue > maxValue ? minValue : maxValue;

    static std::random_device randomDevice;
    static std::mt19937 generator(randomDevice());
    std::uniform_int_distribution<int> distribution(low, high);

    return distribution(generator);
}

bool BattleDice::IsDefence() const
{
    return skillType == SkillType::Defence ||
        faceType == DiceFaceType::Block ||
        faceType == DiceFaceType::Evade;
}

bool BattleDice::IsCounter() const
{
    return skillType == SkillType::Counter || diceType == DiceType::Counter;
}

bool BattleDice::IsBlock() const
{
    return faceType == DiceFaceType::Block;
}

bool BattleDice::IsEvade() const
{
    return faceType == DiceFaceType::Evade;
}
