#pragma once

#include <string>
#include <vector>
#include "SkillData.h"

// stagger는 흐트러짐 수치

struct CorePageData
{
	int id = 0;
	std::wstring name = L"";

	int maxHp = 0;
	int maxStagger = 0;

	int speedMin = 0;
	int speedMax = 0;

	std::vector<SkillData> skills;
};
