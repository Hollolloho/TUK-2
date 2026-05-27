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
			{ SkillType::Defence, DiceFaceType::Block, 1, 4 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 4 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 4 },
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
	AddBattlePage(1001, L"더러운 일격", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 1, 1 },
			{ SkillType::Defence, DiceFaceType::Block, 1, 2 },
		});

	AddBattlePage(1002, L"내장 뜯기", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 1, 2 },
		});

	AddBattlePage(1003, L"물어뜯기", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 1, 2 },
		});

	AddBattlePage(1004, L"골목 습격", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 2 },
		});

	AddBattlePage(1005, L"회피", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 1, 3 },
		});

	AddBattlePage(1006, L"쥐의 생존법", 1, BattlePageGroup::Rats,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 1, 1 },
			{ SkillType::Defence, DiceFaceType::Evade, 1, 2 },
		});
}

void GameDataManager::LoadBlackSilencePages()
{
	AddBattlePage(2001, L"알라스 공방", 0, BattlePageGroup::BlackSilence,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
		});

	AddBattlePage(2002, L"묵 공방", 0, BattlePageGroup::BlackSilence,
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
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 5, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 7, 12 },
		});

	AddBattlePage(2007, L"랑아 공방", 2, BattlePageGroup::BlackSilence,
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
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 1, 2 },
		});

	AddBattlePage(3002, L"일점 찌르기", 0, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
		});

	AddBattlePage(3003, L"이면의 대처", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 4, 10 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
		});

	AddBattlePage(3004, L"화룡참", 2, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Defence, DiceFaceType::Block, 3, 8 },
			{ SkillType::Counter, DiceFaceType::Slash, 4, 8 },
		});

	AddBattlePage(3005, L"감정의 격동", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Block, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 8 },
			{ SkillType::Counter, DiceFaceType::Block, 4, 8 },
		});

	AddBattlePage(3006, L"불꽃의 춤", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Defence, DiceFaceType::Evade, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
		});

	AddBattlePage(3007, L"역공", 3, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Hit, 4, 8 },
			{ SkillType::Defence, DiceFaceType::Block, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Penetrate, 3, 8 },
		});

	AddBattlePage(3008, L"대절단 감정", 4, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Hit, 3, 8 },
			{ SkillType::Counter, DiceFaceType::Slash, 4, 8 },
		});

	AddBattlePage(3009, L"휘몰아치기", 5, BattlePageGroup::Xiao,
		{
			{ SkillType::Attack, DiceFaceType::Slash, 4, 8 },
			{ SkillType::Attack, DiceFaceType::Slash, 3, 8 },
		});
}
