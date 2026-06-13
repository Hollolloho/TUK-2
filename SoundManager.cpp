#include "SoundManager.h"
#include <algorithm>
#include <windows.h>

SoundManager::~SoundManager()
{
	Clear();
}

bool SoundManager::Init()
{
	if (initialized)
	{
		return true;
	}

	FMOD_RESULT result = FMOD::System_Create(&system);
	if (!CheckResult(result, "System_Create"))
	{
		system = nullptr;
		return false;
	}

	result = system->init(64, FMOD_INIT_NORMAL, nullptr);
	if (!CheckResult(result, "System::init"))
	{
		system->release();
		system = nullptr;
		return false;
	}

	initialized = true;
	SetMasterVolume(masterVolume);
	return true;
}

void SoundManager::Update()
{
	if (initialized && system != nullptr)
	{
		system->update();
	}
}

void SoundManager::Clear()
{
	if (system == nullptr)
	{
		initialized = false;
		return;
	}

	StopBgm();

	for (auto& pair : bgmMap)
	{
		if (pair.second != nullptr)
		{
			pair.second->release();
		}
	}
	bgmMap.clear();

	for (auto& pair : sfxMap)
	{
		if (pair.second != nullptr)
		{
			pair.second->release();
		}
	}
	sfxMap.clear();

	system->close();
	system->release();
	system = nullptr;
	currentState = SoundState::None;
	initialized = false;
}

bool SoundManager::LoadBgm(SoundState state, const std::string& path)
{
	if (!initialized || system == nullptr || state == SoundState::None)
	{
		return false;
	}

	FMOD::Sound* sound = nullptr;
	FMOD_RESULT result = system->createStream(
		path.c_str(),
		FMOD_2D | FMOD_LOOP_NORMAL,
		nullptr,
		&sound
	);

	if (!CheckResult(result, "System::createStream"))
	{
		return false;
	}

	auto iter = bgmMap.find(state);
	if (iter != bgmMap.end())
	{
		if (currentState == state)
		{
			StopBgm();
		}

		if (iter->second != nullptr)
		{
			iter->second->release();
		}
		iter->second = sound;
	}
	else
	{
		bgmMap[state] = sound;
	}

	if (currentState == state)
	{
		PlayCurrentBgm();
	}

	return true;
}

bool SoundManager::LoadSfx(const std::string& key, const std::string& path)
{
	if (!initialized || system == nullptr || key.empty())
	{
		return false;
	}

	FMOD::Sound* sound = nullptr;
	FMOD_RESULT result = system->createSound(
		path.c_str(),
		FMOD_2D | FMOD_DEFAULT,
		nullptr,
		&sound
	);

	if (!CheckResult(result, "System::createSound"))
	{
		return false;
	}

	auto iter = sfxMap.find(key);
	if (iter != sfxMap.end())
	{
		if (iter->second != nullptr)
		{
			iter->second->release();
		}
		iter->second = sound;
	}
	else
	{
		sfxMap[key] = sound;
	}

	return true;
}

void SoundManager::ChangeState(SoundState state)
{
	if (!initialized || currentState == state)
	{
		return;
	}

	StopBgm();
	currentState = state;
	PlayCurrentBgm();
}

void SoundManager::PlaySfx(const std::string& key, float volume)
{
	if (!initialized || system == nullptr)
	{
		return;
	}

	auto iter = sfxMap.find(key);
	if (iter == sfxMap.end() || iter->second == nullptr)
	{
		return;
	}

	FMOD::Channel* channel = nullptr;
	FMOD_RESULT result = system->playSound(iter->second, nullptr, false, &channel);
	if (!CheckResult(result, "System::playSound(SFX)") || channel == nullptr)
	{
		return;
	}

	channel->setVolume(std::clamp(volume, 0.0f, 1.0f) * sfxVolume);
}

void SoundManager::StopBgm()
{
	if (bgmChannel != nullptr)
	{
		bgmChannel->stop();
		bgmChannel = nullptr;
	}
}

void SoundManager::SetMasterVolume(float volume)
{
	masterVolume = std::clamp(volume, 0.0f, 1.0f);

	if (system == nullptr)
	{
		return;
	}

	FMOD::ChannelGroup* masterGroup = nullptr;
	if (system->getMasterChannelGroup(&masterGroup) == FMOD_OK &&
		masterGroup != nullptr)
	{
		masterGroup->setVolume(masterVolume);
	}
}

void SoundManager::SetBgmVolume(float volume)
{
	bgmVolume = std::clamp(volume, 0.0f, 1.0f);

	if (bgmChannel != nullptr)
	{
		bgmChannel->setVolume(bgmVolume);
	}
}

void SoundManager::SetSfxVolume(float volume)
{
	sfxVolume = std::clamp(volume, 0.0f, 1.0f);
}

void SoundManager::PlayCurrentBgm()
{
	if (!initialized || system == nullptr || currentState == SoundState::None)
	{
		return;
	}

	auto iter = bgmMap.find(currentState);
	if (iter == bgmMap.end() || iter->second == nullptr)
	{
		return;
	}

	FMOD_RESULT result = system->playSound(iter->second, nullptr, false, &bgmChannel);
	if (!CheckResult(result, "System::playSound(BGM)"))
	{
		bgmChannel = nullptr;
		return;
	}

	bgmChannel->setVolume(bgmVolume);
}

bool SoundManager::CheckResult(FMOD_RESULT result, const char* action) const
{
	if (result == FMOD_OK)
	{
		return true;
	}

	std::string message = "[FMOD] ";
	message += action;
	message += " failed: ";
	message += FMOD_ErrorString(result);
	message += "\n";
	OutputDebugStringA(message.c_str());
	return false;
}
