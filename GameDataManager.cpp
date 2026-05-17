#include "GameDataManager.h"

void GameDataManager::LoadAll()
{
	Clear();

	SkillData lightAttack;
	lightAttack.id = 1;
	lightAttack.name = L"Light Attack";
	lightAttack.cost = 1;
	lightAttack.type = SkillType::Attack;
	lightAttack.minDice = 2;
	lightAttack.maxDice = 5;
	skills.push_back(lightAttack);

	SkillData guard;
	guard.id = 2;
	guard.name = L"Guard";
	guard.cost = 1;
	guard.type = SkillType::Defense;
	guard.minDice = 1;
	guard.maxDice = 4;
	skills.push_back(guard);

	CorePageData basicPage;
	basicPage.id = 1;
	basicPage.name = L"Basic Page";
	basicPage.maxHp = 30;
	basicPage.maxStagger = 15;
	basicPage.speedMin = 1;
	basicPage.speedMax = 3;
	basicPage.skills.push_back(lightAttack);
	basicPage.skills.push_back(guard);
	corePages.push_back(basicPage);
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
