#include "GameDataManager.h"

void GameDataManager::LoadAll()
{
	Clear();

	LoadTutorialPages();
	LoadRatsPages();
	LoadBlackSilencePages();
	LoadXiaoPages();
	LoadIndexPages();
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

bool GameDataManager::GetEnemyEncounterProfile(
	int enemyId,
	EnemyEncounterProfile& profile) const
{
	profile = EnemyEncounterProfile();
	profile.enemyId = enemyId;
	profile.maxLight = 10;

	switch (enemyId)
	{
	case 4101:
		profile.name = L"샤오";
		profile.maxHp = 400;
		profile.maxStagger = 270;
		profile.speedMin = 2;
		profile.speedMax = 7;
		profile.speedDiceCount = 3;
		profile.resistance.hp = {
			ResistanceLevel::Normal,
			ResistanceLevel::Endure,
			ResistanceLevel::Normal };
		profile.resistance.stagger = {
			ResistanceLevel::Normal,
			ResistanceLevel::Normal,
			ResistanceLevel::Endure };
		return true;
	case 4102:
		profile.name = L"미리스";
		profile.maxHp = 196;
		profile.maxStagger = 143;
		profile.speedMin = 2;
		profile.speedMax = 6;
		profile.speedDiceCount = 3;
		profile.resistance.hp = {
			ResistanceLevel::Normal,
			ResistanceLevel::Endure,
			ResistanceLevel::Normal };
		profile.resistance.stagger = {
			ResistanceLevel::Normal,
			ResistanceLevel::Normal,
			ResistanceLevel::Endure };
		return true;
	case 4103:
		profile.name = L"샤오 E.G.O";
		profile.maxHp = 700;
		profile.maxStagger = 550;
		profile.speedMin = 2;
		profile.speedMax = 7;
		profile.speedDiceCount = 5;
		profile.startEmotionLevel = 1;
		profile.resistance.hp = {
			ResistanceLevel::Endure,
			ResistanceLevel::Endure,
			ResistanceLevel::Normal };
		profile.resistance.stagger = {
			ResistanceLevel::Normal,
			ResistanceLevel::Endure,
			ResistanceLevel::Endure };
		return true;
	default:
		return false;
	}
}

BattlePage GameDataManager::CreateBattlePage(const SkillData& skillData) const
{
	BattlePage page(skillData.id, skillData.name, skillData.cost);
	page.areaAttackType = skillData.areaAttackType;
	page.pageEffects = skillData.pageEffects;
	for (const DiceData& diceData : skillData.dices)
	{
		DiceType diceType = DiceType::Normal;
		if (diceData.skillType == SkillType::Counter)
		{
			diceType = DiceType::Counter;
		}
		else if (diceData.skillType == SkillType::Ranged)
		{
			diceType = DiceType::Ranged;
		}
		else if (diceData.skillType == SkillType::AreaAttack)
		{
			diceType = DiceType::Area;
		}
		BattleDice dice(
			diceData.skillType,
			diceData.faceType,
			diceType,
			diceData.minDice,
			diceData.maxDice);
		dice.effectText = diceData.effectText;
		page.AddDice(dice);
	}
	return page;
}

bool GameDataManager::GetStageConfiguration(
	BattleStagePreset preset,
	int& stage,
	std::vector<BattleUnitTemplate>& allies,
	std::vector<BattleUnitTemplate>& enemies) const
{
	const SpriteMetric peteSprite = { { 440, 405, 600, 599 }, 79, 96, 40, 96 };
	const BodyMetric peteBody = { 88, 96, 0, -18, 24, 0 };
	const SpriteMetric indexUnitSprite = { { 450, 235, 744, 650 }, 68, 96, 34, 96 };
	const BodyMetric indexUnitBody = { 88, 96, 0, -18, 18, 0 };
	constexpr bool useMirisInAllySlot2 = true;
	constexpr bool usePeteInAllySlot3 = true;
	constexpr bool useIndexInAllySlot4 = true;
	constexpr bool useXiaoInAllySlot5 = true;

	auto makePlaceholderEnemy = [&](const std::wstring& name, int slotIndex, int corePageId)
		{
			return BattleUnitTemplate{
				name, Team::Enemy, slotIndex,
				L"pete.standing", L"pete", corePageId,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				peteSprite, peteBody, true
			};
		};
	auto makeIndexEnemy = [&](const std::wstring& name, int slotIndex)
		{
			return BattleUnitTemplate{
				name, Team::Enemy, slotIndex,
				L"indexunit.standing", L"indexunit", 4001,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				indexUnitSprite, indexUnitBody, true
			};
		};

	enemies.clear();
	switch (preset)
	{
	case BattleStagePreset::IndexProselytes:
		stage = 2;
		enemies = {
			makeIndexEnemy(L"검지 수행자", 1),
			makeIndexEnemy(L"검지 수행자", 2),
			makeIndexEnemy(L"검지 수행자", 3),
			makeIndexEnemy(L"검지 수행자", 4),
		};
		break;
	case BattleStagePreset::XiaoAndMiris:
		stage = 3;
		enemies = {
			{ L"샤오", Team::Enemy, 1,
				L"xiaodistort.standing", L"xiaodistort", 1101,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				peteSprite, { 96, 112, 0, -18, 24, 0 }, true, 4101 },
			{ L"미리스", Team::Enemy, 2,
				L"miris.standing", L"miris", 1102,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				peteSprite, { 96, 108, 0, -18, 24, 0 }, true, 4102 },
		};
		break;
	case BattleStagePreset::XiaoEgo:
		stage = 4;
		enemies = {
			{ L"샤오", Team::Enemy, 1,
				L"xiaoego.standing", L"xiaoego", 1103,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				peteSprite, { 108, 130, 0, -18, 24, 0 }, true, 4103 }
		};
		break;
	case BattleStagePreset::Rats:
	default:
		stage = 1;
		enemies = {
			{ L"피트", Team::Enemy, 1, L"pete.standing", L"pete", 1001,
				{ 0, 0 }, { 0, 0 }, { 0, 0 }, peteSprite, peteBody, true },
			{ L"레니", Team::Enemy, 2, L"lenny.standing", L"lenny", 1002,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				{ { 496, 409, 619, 598 }, 63, 96, 32, 96 },
				{ 88, 96, 0, 0, 0, 0 }, true },
			{ L"망치", Team::Enemy, 3, L"mangchi.standing", L"mangchi", 1003,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				{ { 439, 417, 608, 598 }, 89, 96, 45, 96 },
				{ 88, 96, 0, 0, 26, -8 }, true },
		};
		break;
	}

	allies = {
		{ L"롤랑", Team::Ally, 1, L"roland.standing", L"roland",
			preset == BattleStagePreset::Rats ? 1 : 2001,
			{ 0, 0 }, { 0, 0 }, { 0, 0 },
			{ { 521, 389, 695, 600 }, 84, 102, 42, 102 },
			{ 88, 102, 0, -18, -28, 0 }, false },
	};

	if (preset != BattleStagePreset::Rats)
	{
		allies[0].imageKey = L"blacksilence.default";
		allies[0].imagePrefix = L"blacksilence";
		allies[0].standingSprite = { { 478, 195, 640, 656 }, 36, 102, 18, 102 };
	}

	auto makeKetherLibrarian = [&](int slotIndex)
		{
			return BattleUnitTemplate{
				L"케테르 사서", Team::Ally, slotIndex,
				L"ketherlibrarian.standing", L"ketherlibrarian", 1,
				{ 0, 0 }, { 0, 0 }, { 0, 0 },
				peteSprite, peteBody, false, 0
			};
		};
	auto addConfiguredAlly = [&](int slotIndex, bool replace,
		const std::wstring& name, const std::wstring& imageKey,
		const std::wstring& imagePrefix, int corePageId,
		const SpriteMetric& sprite, const BodyMetric& body)
		{
			BattleUnitTemplate ally = makeKetherLibrarian(slotIndex);
			if (replace)
			{
				ally.name = name;
				ally.imageKey = imageKey;
				ally.imagePrefix = imagePrefix;
				ally.corePageId = corePageId;
				ally.standingSprite = sprite;
				ally.bodyMetric = body;
			}
			allies.push_back(ally);
		};

	if (preset == BattleStagePreset::IndexProselytes)
	{
		addConfiguredAlly(2, useMirisInAllySlot2, L"미리스",
			L"miris.standing", L"miris", 1102,
			peteSprite, { 96, 108, 0, -18, 24, 0 });
		addConfiguredAlly(3, usePeteInAllySlot3, L"피트",
			L"pete.standing", L"pete", 1, peteSprite, peteBody);
		addConfiguredAlly(4, useIndexInAllySlot4, L"검지 수행자",
			L"indexunit.standing", L"indexunit", 4001,
			indexUnitSprite, indexUnitBody);
	}
	else if (preset == BattleStagePreset::XiaoAndMiris ||
		preset == BattleStagePreset::XiaoEgo)
	{
		addConfiguredAlly(2, useMirisInAllySlot2, L"미리스",
			L"miris.standing", L"miris", 1102,
			peteSprite, { 96, 108, 0, -18, 24, 0 });
		addConfiguredAlly(3, usePeteInAllySlot3, L"피트",
			L"pete.standing", L"pete", 1, peteSprite, peteBody);
		addConfiguredAlly(4, useIndexInAllySlot4, L"검지 수행자",
			L"indexunit.standing", L"indexunit", 4001,
			indexUnitSprite, indexUnitBody);
		addConfiguredAlly(5, useXiaoInAllySlot5, L"샤오",
			L"xiaodistort.standing", L"xiaodistort", 1101,
			peteSprite, { 96, 112, 0, -18, 24, 0 });
	}
	return true;
}
