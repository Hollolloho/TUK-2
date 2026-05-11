#pragma once

#include <string>

// minDice, maxDice로 최저 최대 주사위 수 확인


enum class SkillType
{
	Attack,
	Defense,
	Evade
};

struct SkillData
{
	int id = 0;
	std::wstring name = L"";

	int cost = 0;

	SkillType type = SkillType::Attack;

	int minDice = 0;
	int maxDice = 0;
};
