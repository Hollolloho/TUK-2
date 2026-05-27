#pragma once

#include <vector>
#include "CharacterData.h"

struct PlayerData
{
	std::vector<CharacterData> characters;

	void Clear();
	void AddCharacter(const CharacterData& character);
	CharacterData* GetCharacter(int index);
};
