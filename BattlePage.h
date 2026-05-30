#pragma once

#include <vector>
#include "BattleDice.h"

struct BattlePage
{
    int id = 0;
    std::wstring name = L"";
    int cost = 0;
    std::vector<BattleDice> dices;

    BattlePage() = default;
    BattlePage(int id, const std::wstring& name, int cost);

    void AddDice(const BattleDice& dice);
};
