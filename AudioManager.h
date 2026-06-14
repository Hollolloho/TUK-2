#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>

namespace FMOD
{
    class Channel;
    class Sound;
    class System;
}

class AudioManager
{
public:
    static AudioManager& Instance();

    void Play(const wchar_t* assetPath);
    void PlayBgm(const wchar_t* assetPath);
    void StopBgm();
    void Update();

private:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    FMOD::Sound* GetOrCreateSound(const std::wstring& path);

    FMOD::System* system = nullptr;
    FMOD::Channel* bgmChannel = nullptr;
    std::wstring currentBgmPath;
    std::unordered_map<std::wstring, FMOD::Sound*> soundCache;
    std::unordered_set<std::wstring> failedSoundPaths;
};
