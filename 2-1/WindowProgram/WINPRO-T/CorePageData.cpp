#include "GameDataManager.h"

bool CorePageData::HasSpeed1Passive() const
{
	switch (id)
	{
	case 2003:
	case 2101:
		return true;
	default:
		return false;
	}
}

bool CorePageData::HasSpeed3Passive() const
{
	switch (id)
	{
	case 2001: // 롤랑
	case 2102: // 속도3 주고 싶은 핵심책장
	case 1101:
	case 1103:
	case 2103:
		return true;
	default:
		return false;
	}
}

int CorePageData::GetSpeedDiceBonus(int emotionLevel) const
{
	if (HasSpeed3Passive())
	{
		return emotionLevel >= 3 ? 2 : 1;
	}

	if (HasSpeed1Passive())
	{
		return 1;
	}

	return 0;
}

void GameDataManager::LoadCorePages()
{
	CorePageResistanceData normalResistance;
	CorePageResistanceData peteResistance = MakeResistance(
		ResistanceLevel::Weak,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Weak,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal);
	CorePageResistanceData lennyResistance = MakeResistance(
		ResistanceLevel::Normal,
		ResistanceLevel::Weak,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Weak,
		ResistanceLevel::Normal);
	CorePageResistanceData mangchiResistance = MakeResistance(
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Weak,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Weak);
	CorePageResistanceData rolandResistance = MakeResistance(
		ResistanceLevel::Endure,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure,
		ResistanceLevel::Normal);
	CorePageResistanceData blackSilenceResistance = MakeResistance(
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure);

	CorePageResistanceData indexResistance = MakeResistance(
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure);

	CorePageResistanceData marichaCedricResistance = MakeResistance(
		ResistanceLevel::Endure,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure);

	CorePageResistanceData xiaoMirisResistance = MakeResistance(
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure,
		ResistanceLevel::Normal,
		ResistanceLevel::Normal,
		ResistanceLevel::Endure);

	AddCorePage(1, L"기본 책장", 30, 15, 1, 4, { 1, 1, 2, 2, 3, 3, 4, 4, 4 }, normalResistance);
	AddCorePage(1001, L"피트", 10, 5, 1, 2, { 1001, 1001, 1003, 1004, 1005 }, peteResistance);
	AddCorePage(1002, L"레니", 10, 5, 1, 2, { 1002, 1002, 1003, 1004, 1005 }, lennyResistance);
	AddCorePage(1003, L"망치", 10, 5, 1, 2, { 1006, 1006, 1003, 1004, 1005 }, mangchiResistance);
	AddCorePage(1101, L"샤오", 400, 56, 2, 7, { 3001, 3002, 3003, 3004, 3005, 3006, 3007, 3008, 3009, 3020 }, xiaoMirisResistance);
	AddCorePage(1102, L"미리스", 196, 143, 2, 6, { 3002, 3003, 3005, 3007, 3008, 3021 }, xiaoMirisResistance);
	AddCorePage(1103, L"샤오", 1000, 350, 3, 8,
		{ 3010, 3011, 3012, 3013, 3014, 3015, 3016, 3018, 3019, 3004, 3005, 3008, 3022 },
		xiaoMirisResistance);
	AddCorePage(1005, L"검지 수행자", 45, 24, 2, 6,
		{ 4001, 4002, 4003, 4004, 4005, 4006, 4007 },
		indexResistance);
	AddCorePage(2001, L"검은침묵", 106, 56, 2, 7,
		{ 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008, 2009 },
		blackSilenceResistance);
	AddCorePage(2002, L"맥심", 33, 20, 2, 4, { 1501, 1501, 1502, 1502, 1503, 1504, 1505, 1506, 1506}, peteResistance);
	AddCorePage(2003, L"에덴", 79, 41, 2, 6,	{ 4001, 4002, 4003, 4004, 4005, 4006, 4007 },
		indexResistance);
	AddCorePage(2101, L"세드릭", 86, 48, 2, 6, { 3001, 3002, 3003, 3005, 3007, 3008, 3020, 3021 }, marichaCedricResistance);
	AddCorePage(2102, L"마리차", 101, 58, 2, 7, { 3001, 3002, 3003, 3004, 3005, 3006, 3007, 3008, 3009 }, marichaCedricResistance);
	AddCorePage(2103, L"마리차", 101, 58, 2, 7,
		{ 3011, 3012, 3013, 3014, 3015, 3016, 3018, 3019, 3004, 3005, 3008, 3022 },
		marichaCedricResistance);

}

CorePageResistanceData GameDataManager::MakeResistance(
	ResistanceLevel hpSlash,
	ResistanceLevel hpPenetrate,
	ResistanceLevel hpHit,
	ResistanceLevel staggerSlash,
	ResistanceLevel staggerPenetrate,
	ResistanceLevel staggerHit)
{
	CorePageResistanceData resistance;
	resistance.hp.slash = hpSlash;
	resistance.hp.penetrate = hpPenetrate;
	resistance.hp.hit = hpHit;
	resistance.stagger.slash = staggerSlash;
	resistance.stagger.penetrate = staggerPenetrate;
	resistance.stagger.hit = staggerHit;
	return resistance;
}
