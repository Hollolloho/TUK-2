#pragma once

#include <string>
#include <vector>

// minDice, maxDice로 최저 최대 주사위 수 확인


enum class SkillType
{
	Attack,
	Ranged,
	Defence,
	AreaAttack,
	Counter
};

enum class DiceFaceType
{
	Slash,
	Penetrate,
	Hit,
	Block,
	Evade
};

enum class BattlePageGroup
{
	Tutorial,
	Rats,
	BlackSilence,
	Xiao,
	Index
};

enum class AreaAttackType
{
	None,
	Individual,
	Summation
};

struct DiceData
{
	SkillType skillType = SkillType::Attack;
	DiceFaceType faceType = DiceFaceType::Slash;
	int minDice = 0;
	int maxDice = 0;
	std::wstring effectText = L"";
};

struct SkillData
{
	int id = 0;
	std::wstring name = L"";

	int cost = 0;
	BattlePageGroup group = BattlePageGroup::Tutorial;
	AreaAttackType areaAttackType = AreaAttackType::None;

	std::vector<DiceData> dices;
	std::vector<std::wstring> pageEffects;
};
