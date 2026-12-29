#include "GameDataManager.h"

void GameDataManager::LoadTutorialPages()
{
	AddBattlePage(1, L"가벼운 공격", 1, BattlePageGroup::Tutorial,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 2, 3 },
			{ SkillType::Attack, DiceFaceType::Hit, 1, 4 },
		});

	AddBattlePage(2, L"가벼운 방어", 1, BattlePageGroup::Tutorial,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 1, 5 },
			{ SkillType::Defence, DiceFaceType::Block, 2, 3 },
			{ SkillType::Attack, DiceFaceType::Slash, 1, 2 },
		});

	AddBattlePage(3, L"공격과 수비", 2, BattlePageGroup::Tutorial,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 6 },
			{ SkillType::Defence, DiceFaceType::Block, 2, 6 },
		});

	AddBattlePage(4, L"집중 공격", 3, BattlePageGroup::Tutorial,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 3, 5 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 5 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 3 },
		});
}

void GameDataManager::LoadRatsPages()
{
	AddBattlePage(1001, L"더러운 타격", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 1, 1 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 2 },
		});

	AddBattlePage(1002, L"내장 담기", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 1, 2 },
		});

	AddBattlePage(1003, L"물어뜯기", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 1, 2 },
		});

	AddBattlePage(1004, L"골목 돌파", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 2 },
		});

	AddBattlePage(1005, L"튀어", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 1, 3 },
		});

	AddBattlePage(1006, L"쥐의 생존법", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 1, 1 },
			{ SkillType::Defence, DiceFaceType::Evade, 1, 2 },
		});

	// Upgraded Maxim (Ally Pete) versions
	AddBattlePage(1501, L"더러운 타격", 2, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 3, 7 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 3 },
		});

	AddBattlePage(1502, L"내장 담기", 3, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 3, 6 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 5 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 4 },
		});

	AddBattlePage(1503, L"물어뜯기", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 1, 4 },
			{ SkillType::Attack, DiceFaceType::Hit, 1, 4 },
		});

	AddBattlePage(1504, L"골목 돌파", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 8 },
		});

	AddBattlePage(1505, L"튀어", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 1, 6 },
			{ SkillType::Defence, DiceFaceType::Evade, 1, 6 },
			{ SkillType::Attack, DiceFaceType::Slash, 1, 4 },
		});

	AddBattlePage(1506, L"쥐의 생존법", 2, BattlePageGroup::Rats,
		{
			{ SkillType::Defence, DiceFaceType::Block, 1, 6 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 4 },
			{ SkillType::Defence, DiceFaceType::Evade, 1, 7 },
		});
}

void GameDataManager::LoadBlackSilencePages()
{
	AddBattlePage(2001, L"느티나무 공방", 0, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
		});

	AddBattlePage(2002, L"랑아 공방", 0, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 7 },
		});

	AddBattlePage(2003, L"늙은소년 공방", 1, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Defence, DiceFaceType::Block, 5, 9 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
		});

	AddBattlePage(2004, L"알라스 공방", 2, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 5, 9 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 5, 8 },
		});

	AddBattlePage(2005, L"묵 공방", 2, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 8, 15 },
		});

	AddBattlePage(2006, L"로직 아틀리에", 2, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Ranged, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Ranged, DiceFaceType::Penetrate, 5, 8 },
			{ SkillType::Ranged, DiceFaceType::Hit, 7, 12 },
		});

	AddBattlePage(2007, L"뒤랑달", 2, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 5, 9 },
			{ SkillType::Attack, DiceFaceType::Slash, 5, 9 },
		});

	AddBattlePage(2008, L"크리스탈 아틀리에", 3, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 8, 11 },
			{ SkillType::Attack, DiceFaceType::Slash, 7, 11 },
			{ SkillType::Attack, DiceFaceType::Slash, 7, 11 },
			{ SkillType::Counter, DiceFaceType::Slash, 4, 8 },
		});

	AddBattlePage(2009, L"휠스 인더스트리", 4, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 14, 24 },
			{ SkillType::Defence, DiceFaceType::Block, 5, 8 },
		});

	AddBattlePage(2010, L"Furioso", 3, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 20, 39 },
		});
}

void GameDataManager::LoadXiaoPages()
{
	AddBattlePage(3001, L"정면 돌파", 0, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 2, 7 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 2 },
		});

	AddBattlePage(3002, L"일점 찌르기", 0, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 9 },
		});

	AddBattlePage(3003, L"내면의 열혈", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 4, 9 },
			{ SkillType::Attack, DiceFaceType::Slash, 6, 10 },
		});

	AddBattlePage(3004, L"화룡참", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 5, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
			{ SkillType::Defence, DiceFaceType::Block, 4, 7 },
			{ SkillType::Counter, DiceFaceType::Slash, 3, 7 },
		});

	AddBattlePage(3005, L"감정의 격동", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 5, 9 },
			{ SkillType::Attack, DiceFaceType::Slash, 4, 9 },
			{ SkillType::Counter, DiceFaceType::Block, 3, 7 },
		});

	AddBattlePage(3006, L"불꽃의 윤무", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 5, 9 },
			{ SkillType::Attack, DiceFaceType::Slash, 6, 9 },
			{ SkillType::Attack, DiceFaceType::Hit, 5, 9 },
		});

	AddBattlePage(3007, L"협공", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 4, 8 },
			{ SkillType::Defence, DiceFaceType::Block, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 8 },
		});

	AddBattlePage(3008, L"타오르는 감정", 4, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 7, 11 },
			{ SkillType::Attack, DiceFaceType::Hit, 6, 11 },
			{ SkillType::Counter, DiceFaceType::Slash, 3, 8 },
		});

	AddBattlePage(3009, L"휘몰아치기-애", 5, BattlePageGroup::Xiao,
		{
			{ SkillType::AreaAttack, DiceFaceType::Slash, 3, 7 },
			{ SkillType::AreaAttack, DiceFaceType::Slash, 8, 20 },
		}).areaAttackType = AreaAttackType::Individual;

	AddBattlePage(3020, L"전면전", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Defence, DiceFaceType::Block, 4, 7 },
		});

	AddBattlePage(3022, L"격렬한 불꽃", 1, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 3, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
		});

	AddBattlePage(3010, L"역린", 0, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 5, 5 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
		});
	AddBattlePage(3011, L"포뢰", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::AreaAttack, DiceFaceType::Hit, 4, 8 },
		}).areaAttackType = AreaAttackType::Individual;
	AddBattlePage(3012, L"폐안", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 6, 9 },
			{ SkillType::Defence, DiceFaceType::Block, 5, 8 },
			{ SkillType::Counter, DiceFaceType::Block, 3, 8 },
		});
	AddBattlePage(3013, L"초도", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Counter, DiceFaceType::Block, 6, 9 },
			{ SkillType::Counter, DiceFaceType::Slash, 3, 8 },
		});
	AddBattlePage(3014, L"비희", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 7, 10 },
			{ SkillType::Defence, DiceFaceType::Block, 4, 8 },
		});
	AddBattlePage(3015, L"애자", 4, BattlePageGroup::Xiao,
		{
			{ SkillType::AreaAttack, DiceFaceType::Hit, 4, 10 },
			{ SkillType::AreaAttack, DiceFaceType::Hit, 4, 8 },
		}).areaAttackType = AreaAttackType::Individual;
	AddBattlePage(3016, L"금예", 4, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 15, 28 },
		});
	AddBattlePage(3018, L"이문", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 5, 9 },
			{ SkillType::Defence, DiceFaceType::Block, 6, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 5, 9 },
		});
	AddBattlePage(3019, L"도철", 5, BattlePageGroup::Xiao,
		{
			{ SkillType::AreaAttack, DiceFaceType::Slash, 25, 30 },
		}).areaAttackType = AreaAttackType::Summation;
	AddBattlePage(3021, L"염룡권", 4, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 3, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 13, 28 },
		});
}

void GameDataManager::LoadIndexPages()
{
	AddBattlePage(4001, L"믿음", 1, BattlePageGroup::Index,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 8 },
			{ SkillType::Attack, DiceFaceType::Slash, 2, 6 },
		});

	AddBattlePage(4002, L"목표 포착", 1, BattlePageGroup::Index,
		{
			{ SkillType::Defence, DiceFaceType::Block, 2, 5 },
			{ SkillType::Defence, DiceFaceType::Block, 2, 5 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
		});

	AddBattlePage(4003, L"수행자의 검", 1, BattlePageGroup::Index,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 4, 7 },
		});

	AddBattlePage(4004, L"지령이 향하는 곳", 2, BattlePageGroup::Index,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 7 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 7 },
		});

	AddBattlePage(4005, L"지령 수행", 2, BattlePageGroup::Index,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 3, 6 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 5 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 4 },
		});

	AddBattlePage(4006, L"처형", 2, BattlePageGroup::Index,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 3, 5 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 6 },
		});

	AddBattlePage(4007, L"지령의 뜻", 3, BattlePageGroup::Index,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 3, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 7 },
		});

}
