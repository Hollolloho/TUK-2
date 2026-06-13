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
	float masterVolume = 0.5f;
	float bgmVolume = 0.5f;
	float sfxVolume = 0.5f;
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
	void SetMasterVolume(float volume);
	void SetBgmVolume(float volume);
	void SetSfxVolume(float volume);

	SoundState GetCurrentState() const { return currentState; }
	float GetMasterVolume() const { return masterVolume; }
	float GetBgmVolume() const { return bgmVolume; }
	float GetSfxVolume() const { return sfxVolume; }
	bool IsInitialized() const { return initialized; }
};
