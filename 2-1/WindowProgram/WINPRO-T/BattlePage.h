#pragma once

#include <vector>
#include "BattleDice.h"

enum class BattlePageEffectTrigger
{
    SceneStart,
    OnEquip,
    CombatStart,
    MassAttack,
    OnUse,
    ClashStart,
    OnHit,
    OnClashWin,
    OnClashLose,
    OnDiceRoll,
    SceneEnd
};

enum class BattlePageEffectKind
{
    RecoverStagger,
    RecoverLight,
    ApplyStrength,
    ApplyFeeble,
    ApplyProtection,
    ApplyVulnerable,
    ApplyBleed,
    BonusDamage
};

struct BattlePageEffect
{
    BattlePageEffectTrigger trigger = BattlePageEffectTrigger::OnUse;
    BattlePageEffectKind kind = BattlePageEffectKind::RecoverStagger;
    int amount = 0;
    bool applyToTarget = false;
};

struct BattlePage
{
    int id = 0;
    std::wstring name = L"";
    int cost = 0;
    AreaAttackType areaAttackType = AreaAttackType::None;
    std::vector<BattleDice> dices;
    std::vector<std::wstring> pageEffects;

    BattlePage() = default;
    BattlePage(int id, const std::wstring& name, int cost);

    void AddDice(const BattleDice& dice);
    BattlePage WithoutCounterDice() const;
    BattlePage DefenceDiceFrom(int startIndex) const;
    BattlePage CounterDiceOnly() const;
    bool IsRanged() const;
    bool IsAreaAttack() const;
};

struct BattlePageRuntime : BattlePage
{
    bool equipped = false;
    bool combatStarted = false;
    bool destroyedByMassAttack = false;
    bool used = false;
    bool hit = false;
    bool consumed = false;

    BattlePageRuntime() = default;
    BattlePageRuntime(const BattlePage& source)
        : BattlePage(source)
    {
    }

    BattlePageRuntime& operator=(const BattlePage& source)
    {
        static_cast<BattlePage&>(*this) = source;
        equipped = false;
        combatStarted = false;
        destroyedByMassAttack = false;
        used = false;
        hit = false;
        consumed = false;
        return *this;
    }
};
