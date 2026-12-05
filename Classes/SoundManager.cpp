#include "SoundManager.h"
#include "Assets.h"
#include "audio/include/AudioEngine.h"
#include "base/ccMacros.h"
#include "math/Vec2.h"
#include "platform/CCFileUtils.h"
#include <algorithm>

#ifdef ERROR
#undef ERROR
#endif

using cocos2d::experimental::AudioEngine;

SoundManager::SoundManager()
    : _musicId(AudioEngine::INVALID_AUDIO_ID), _engineId(AudioEngine::INVALID_AUDIO_ID)
{
}

SoundManager& SoundManager::getInstance()
{
    static SoundManager instance;
    return instance;
}

bool SoundManager::hasAudioFile(const char* path)
{
    if (!path || !*path) return false;
    auto files = cocos2d::FileUtils::getInstance();
    const bool notify = files->isPopupNotify();
    files->setPopupNotify(false);
    const bool exists = files->isFileExist(path);
    files->setPopupNotify(notify);
    return exists;
}

void SoundManager::playMusic(const char* path, bool loop)
{
    if (path && _musicPath == path && _musicId != AudioEngine::INVALID_AUDIO_ID
        && AudioEngine::getState(_musicId) != AudioEngine::AudioState::ERROR) return;
    stopMusic();
    if (!hasAudioFile(path)) return;
    _musicId = AudioEngine::play2d(path, loop, _volume);
    if (_musicId != AudioEngine::INVALID_AUDIO_ID) _musicPath = path;
}

void SoundManager::stopMusic()
{
    if (_musicId == AudioEngine::INVALID_AUDIO_ID) return;
    AudioEngine::stop(_musicId);
    _musicId = AudioEngine::INVALID_AUDIO_ID;
    _musicPath.clear();
}

void SoundManager::preloadSfx(const char* path)
{
    if (hasAudioFile(path)) AudioEngine::preload(path);
}

void SoundManager::playSfx(const char* path)
{
    if (!hasAudioFile(path)) return;
    const auto finished = [](int id) {
        return AudioEngine::getState(id) == AudioEngine::AudioState::ERROR;
    };
    _sfxIds.erase(std::remove_if(_sfxIds.begin(), _sfxIds.end(), finished), _sfxIds.end());

    const int id = AudioEngine::play2d(path, false, _volume);
    if (id != AudioEngine::INVALID_AUDIO_ID) _sfxIds.push_back(id);
}

void SoundManager::setVolume(float volume)
{
    _volume = cocos2d::clampf(volume, 0.0f, 1.0f);
    if (_musicId != AudioEngine::INVALID_AUDIO_ID) AudioEngine::setVolume(_musicId, _volume);
    if (_engineId != AudioEngine::INVALID_AUDIO_ID) AudioEngine::setVolume(_engineId, _volume);
    for (int id : _sfxIds) AudioEngine::setVolume(id, _volume);
}

void SoundManager::startEngine()
{
    if (_engineId != AudioEngine::INVALID_AUDIO_ID || !hasAudioFile(Assets::SFX_CAR_ENGINE)) return;
    _engineId = AudioEngine::play2d(Assets::SFX_CAR_ENGINE, true, _volume);
}

void SoundManager::stopEngine()
{
    if (_engineId == AudioEngine::INVALID_AUDIO_ID) return;
    AudioEngine::stop(_engineId);
    _engineId = AudioEngine::INVALID_AUDIO_ID;
}