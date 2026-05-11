#pragma once

#include <vector>
#include "SkillData.h"
#include "CorePageData.h"

class GameDataManager
{
private:
	std::vector<SkillData> skills;
	std::vector<CorePageData> corePages;

public:
	void LoadAll();
	void Clear();

	SkillData* GetSkill(int id);
	CorePageData* GetCorePage(int id);
};
