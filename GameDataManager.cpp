#include "GameDataManager.h"

void GameDataManager::LoadAll()
{
	Clear();

	LoadTutorialPages();
	LoadRatsPages();
	LoadBlackSilencePages();
	LoadXiaoPages();
	LoadCorePages();
}

SkillData& GameDataManager::AddBattlePage(int id, const std::wstring& name, int cost, BattlePageGroup group, std::initializer_list<DiceData> dices)
{
	SkillData skill;
	skill.id = id;
	skill.name = name;
	skill.cost = cost;
	skill.group = group;
	skill.dices.assign(dices.begin(), dices.end());

	skills.push_back(skill);
	return skills.back();
}

CorePageData& GameDataManager::AddCorePage(int id, const std::wstring& name, int maxHp, int maxStagger, int speedMin, int speedMax, std::initializer_list<int> skillIds, const CorePageResistanceData& resistance)
{
	CorePageData corePage;
	corePage.id = id;
	corePage.name = name;
	corePage.maxHp = maxHp;
	corePage.maxStagger = maxStagger;
	corePage.speedMin = speedMin;
	corePage.speedMax = speedMax;
	corePage.resistance = resistance;

	for (int skillId : skillIds)
	{
		SkillData* skill = GetSkill(skillId);
		if (skill != nullptr)
		{
			corePage.skills.push_back(*skill);
		}
	}

	corePages.push_back(corePage);
	return corePages.back();
}

void GameDataManager::Clear()
{
	skills.clear();
	corePages.clear();
}

SkillData* GameDataManager::GetSkill(int id)
{
	for (int i = 0; i < (int)skills.size(); i++)
	{
		if (skills[i].id == id)
		{
			return &skills[i];
		}
	}

	return nullptr;
}

CorePageData* GameDataManager::GetCorePage(int id)
{
	for (int i = 0; i < (int)corePages.size(); i++)
	{
		if (corePages[i].id == id)
		{
			return &corePages[i];
		}
	}

	return nullptr;
}
