#pragma once

#include <string>
#include "Common.h"
#include "CorePageData.h"

// id 로 캐릭터를 구분함
// ex) 롤랑은 1, 샤오는 1001 이런식으로 구분,

struct CharacterData
{
	int id = 0;
	std::wstring name = L"";

	Team team = Team::Ally;

	CorePageData corePage;
};
