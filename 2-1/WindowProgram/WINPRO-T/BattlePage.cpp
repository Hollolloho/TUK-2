#include "BattlePage.h"
#include <algorithm>

BattlePage::BattlePage(int id, const std::wstring& name, int cost)
    : id(id), name(name), cost(cost)
{
}

void BattlePage::AddDice(const BattleDice& dice)
{
    dices.push_back(dice);
}

BattlePage BattlePage::WithoutCounterDice() const
{
    BattlePage filtered = *this;
    filtered.dices.clear();
    for (const BattleDice& dice : dices)
    {
        if (!dice.IsCounter())
        {
            filtered.dices.push_back(dice);
        }
    }
    return filtered;
}

BattlePage BattlePage::DefenceDiceFrom(int startIndex) const
{
    BattlePage filtered = *this;
    filtered.dices.clear();
    for (int i = (std::max)(0, startIndex); i < static_cast<int>(dices.size()); ++i)
    {
        if (dices[i].IsDefence())
        {
            filtered.dices.push_back(dices[i]);
        }
    }
    return filtered;
}

BattlePage BattlePage::CounterDiceOnly() const
{
    BattlePage filtered = *this;
    filtered.dices.clear();
    for (const BattleDice& dice : dices)
    {
        if (dice.IsCounter())
        {
            filtered.dices.push_back(dice);
        }
    }
    return filtered;
}

bool BattlePage::IsRanged() const
{
    return !dices.empty() &&
        std::all_of(dices.begin(), dices.end(), [](const BattleDice& dice)
        {
            return dice.skillType == SkillType::Ranged || dice.diceType == DiceType::Ranged;
        });
}

bool BattlePage::IsAreaAttack() const
{
    return std::any_of(dices.begin(), dices.end(), [](const BattleDice& dice)
    {
        return dice.skillType == SkillType::AreaAttack || dice.diceType == DiceType::Area;
    });
}
