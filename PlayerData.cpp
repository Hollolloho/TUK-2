#include "PlayerData.h"

void PlayerData::Clear()
{
	characters.clear();
}

void PlayerData::AddCharacter(const CharacterData& character)
{
	characters.push_back(character);
}

CharacterData* PlayerData::GetCharacter(int index)
{
	if (index < 0 || index >= (int)characters.size())
	{
		return nullptr;
	}

	return &characters[index];
}