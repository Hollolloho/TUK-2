#pragma once

#include "Sound.h"
#include <map>
#include <string>

class SoundManager
{
private:
	FMOD::System* system = nullptr;
	FMOD::Channel* bgmChannel = nullptr;

	std::map<SoundState, FMOD::Sound*> bgmMap;
	std::map<std::string, FMOD::Sound*> sfxMap;

	SoundState currentState = SoundState::None;
	bool initialized = false;

	bool CheckResult(FMOD_RESULT result, const char* action) const;
	void PlayCurrentBgm();

public:
	SoundManager() = default;
	~SoundManager();

	bool Init();
	void Update();
	void Clear();

	bool LoadBgm(SoundState state, const std::string& path);
	bool LoadSfx(const std::string& key, const std::string& path);

	void ChangeState(SoundState state);
	void PlaySfx(const std::string& key, float volume = 1.0f);
	void StopBgm();

	SoundState GetCurrentState() const { return currentState; }
	bool IsInitialized() const { return initialized; }
};
