#pragma once

#include <initializer_list>
#include <vector>
#include "SkillData.h"
#include "CorePageData.h"

class GameDataManager
{
private:
	std::vector<SkillData> skills;
	std::vector<CorePageData> corePages;

	void LoadTutorialPages();
	void LoadRatsPages();
	void LoadBlackSilencePages();
	void LoadCorePages();
	void LoadXiaoPages();
	void LoadIndexPages();

	CorePageResistanceData MakeResistance(
		ResistanceLevel hpSlash,
		ResistanceLevel hpPenetrate,
		ResistanceLevel hpHit,
		ResistanceLevel staggerSlash,
		ResistanceLevel staggerPenetrate,
		ResistanceLevel staggerHit);
	SkillData& AddBattlePage(int id, const std::wstring& name, int cost, BattlePageGroup group, std::initializer_list<DiceData> dices);
	CorePageData& AddCorePage(int id, const std::wstring& name, int maxHp, int maxStagger, int speedMin, int speedMax, std::initializer_list<int> skillIds, const CorePageResistanceData& resistance = CorePageResistanceData{});

public:
	void LoadAll();
	void Clear();

	SkillData* GetSkill(int id);
	CorePageData* GetCorePage(int id);
};
