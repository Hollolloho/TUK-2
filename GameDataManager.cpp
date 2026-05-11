#include "GameDataManager.h"

void GameDataManager::LoadAll()
{
	Clear();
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
