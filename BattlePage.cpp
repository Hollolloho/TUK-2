#include "BattlePage.h"

BattlePage::BattlePage(int id, const std::wstring& name, int cost)
    : id(id), name(name), cost(cost)
{
}

void BattlePage::AddDice(const BattleDice& dice)
{
    dices.push_back(dice);
}
