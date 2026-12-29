#pragma once

#include <string>
#include <vector>
#include "SkillData.h"

// stagger는 흐트러짐 수치

enum class ResistanceLevel
{
	Fatal,
	Weak,
	Normal,
	Endure,
	Ineffective
};

struct AttackResistanceData
{
	ResistanceLevel slash = ResistanceLevel::Normal;
	ResistanceLevel penetrate = ResistanceLevel::Normal;
	ResistanceLevel hit = ResistanceLevel::Normal;
};

struct CorePageResistanceData
{
	AttackResistanceData hp;
	AttackResistanceData stagger;
};

struct CorePageData
{
	int id = 0;
	std::wstring name = L"";

	int maxHp = 0;
	int maxStagger = 0;

	int speedMin = 0;
	int speedMax = 0;

	CorePageResistanceData resistance;
	std::vector<SkillData> skills;

	bool HasSpeed1Passive() const;
	bool HasSpeed3Passive() const;
	int GetSpeedDiceBonus(int emotionLevel) const;
};
