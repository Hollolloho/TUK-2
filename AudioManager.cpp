#include "AudioManager.h"

#include <fmod.hpp>

#include <filesystem>
#include <windows.h>

namespace
{
    void LogAudioFailure(const std::wstring& message)
    {
        OutputDebugStringW((L"[AudioManager] " + message + L"\n").c_str());
    }
}

AudioManager& AudioManager::Instance()
{
    static AudioManager instance;
    return instance;
}

AudioManager::AudioManager()
{
    if (FMOD::System_Create(&system) != FMOD_OK)
    {
        LogAudioFailure(L"FMOD system creation failed.");
        system = nullptr;
        return;
    }

    if (system->init(64, FMOD_INIT_NORMAL, nullptr) != FMOD_OK)
    {
        LogAudioFailure(L"FMOD system initialization failed.");
        system->release();
        system = nullptr;
    }
}

AudioManager::~AudioManager()
{
    StopBgm();

    for (auto& [path, sound] : soundCache)
    {
        if (sound != nullptr)
        {
            sound->release();
        }
    }
    soundCache.clear();

    if (system != nullptr)
    {
        system->close();
        system->release();
    }
}

void AudioManager::Play(const wchar_t* assetPath)
{
    if (system == nullptr || assetPath == nullptr || assetPath[0] == L'\0')
    {
        return;
    }

    std::error_code error;
    std::filesystem::path path = std::filesystem::absolute(assetPath, error);
    if (error || !std::filesystem::exists(path))
    {
        std::wstring failedPath = error ? std::wstring(assetPath) : path.wstring();
        if (failedSoundPaths.insert(failedPath).second)
        {
            LogAudioFailure(L"Sound file not found: " + failedPath);
        }
        return;
    }

    FMOD::Sound* sound = GetOrCreateSound(path.wstring());
    if (sound == nullptr)
    {
        return;
    }

    if (system->playSound(sound, nullptr, false, nullptr) != FMOD_OK)
    {
        LogAudioFailure(L"Failed to play sound: " + path.wstring());
    }
}

void AudioManager::PlayBgm(const wchar_t* assetPath)
{
    if (system == nullptr || assetPath == nullptr || assetPath[0] == L'\0')
    {
        StopBgm();
        return;
    }

    std::error_code error;
    std::filesystem::path path = std::filesystem::absolute(assetPath, error);
    if (error || !std::filesystem::exists(path))
    {
        std::wstring failedPath = error ? std::wstring(assetPath) : path.wstring();
        if (failedSoundPaths.insert(failedPath).second)
        {
            LogAudioFailure(L"BGM file not found: " + failedPath);
        }
        return;
    }

    std::wstring absolutePath = path.wstring();
    bool isPlaying = false;
    if (bgmChannel != nullptr)
    {
        bgmChannel->isPlaying(&isPlaying);
    }
    if (isPlaying && currentBgmPath == absolutePath)
    {
        return;
    }

    StopBgm();

    FMOD::Sound* sound = GetOrCreateSound(absolutePath);
    if (sound == nullptr)
    {
        return;
    }

    sound->setMode(FMOD_LOOP_NORMAL);
    if (system->playSound(sound, nullptr, false, &bgmChannel) == FMOD_OK)
    {
        currentBgmPath = absolutePath;
    }
    else
    {
        LogAudioFailure(L"Failed to play BGM: " + absolutePath);
        bgmChannel = nullptr;
    }
}

void AudioManager::StopBgm()
{
    if (bgmChannel != nullptr)
    {
        bgmChannel->stop();
        bgmChannel = nullptr;
    }
    currentBgmPath.clear();
}

void AudioManager::Update()
{
    if (system != nullptr)
    {
        system->update();
    }
}

FMOD::Sound* AudioManager::GetOrCreateSound(const std::wstring& path)
{
    auto cached = soundCache.find(path);
    if (cached != soundCache.end())
    {
        return cached->second;
    }

    std::filesystem::path filesystemPath(path);
    std::u8string utf8Path = filesystemPath.u8string();
    FMOD::Sound* sound = nullptr;
    if (system->createSound(
            reinterpret_cast<const char*>(utf8Path.c_str()),
            FMOD_DEFAULT,
            nullptr,
            &sound) != FMOD_OK)
    {
        if (failedSoundPaths.insert(path).second)
        {
            LogAudioFailure(L"Failed to create sound: " + path);
        }
        return nullptr;
    }

    soundCache.emplace(path, sound);
    return sound;
}
