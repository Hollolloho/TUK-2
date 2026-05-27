#include "GameDataManager.h"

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

	AddCorePage(1, L"기본 책장", 30, 15, 1, 4, { 1, 1, 2, 2, 3, 3, 4, 4, 4 }, normalResistance);
	AddCorePage(1001, L"피트", 10, 5, 1, 2, { 1001, 1001, 1003, 1004, 1005 }, peteResistance);
	AddCorePage(1002, L"레니", 10, 5, 1, 2, { 1002, 1002, 1003, 1004, 1005 }, lennyResistance);
	AddCorePage(1003, L"망치", 10, 5, 1, 2, { 1006, 1006, 1003, 1004, 1005 }, mangchiResistance);
	AddCorePage(1101, L"샤오", 106, 56, 2, 7, { 3001, 3002, 3003, 3004, 3005, 3006, 3007, 3008, 3009 }, rolandResistance);
	AddCorePage(2001, L"검은침묵", 106, 56, 2, 7, { 2001, 2002, 2003, 2004, 2005, 2006, 2007, 2008, 2009 }, rolandResistance);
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
