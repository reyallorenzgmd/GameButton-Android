
#include "MusicPlayback.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/fmod/fmod.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace separate_song::music_playback {

namespace {

FMOD::ChannelGroup* musicGroup = nullptr;
FMOD::Sound* currentSound = nullptr;
FMOD::Channel* currentChannel = nullptr;

std::vector<FMOD::Sound*> retiredSounds;

float currentVolume = 1.0f;

float savedGameMusicVolume = 1.0f;
float savedBackgroundGroupVolume = 1.0f;

bool gameMusicMuted = false;

float sanitizeVolume(float volume) {
    if (!std::isfinite(volume))
        return 1.0f;

    return std::clamp(volume, 0.0f, 1.0f);
}

FMODAudioEngine* getAudioEngine() {
    return FMODAudioEngine::get();
}

void muteGameMusic() {
    auto* engine = getAudioEngine();

    if (!engine || !engine->m_backgroundMusicChannel)
        return;

    if (gameMusicMuted)
        return;

    savedGameMusicVolume = engine->m_musicVolume;

    if (
        engine->m_backgroundMusicChannel->getVolume(
            &savedBackgroundGroupVolume
        ) != FMOD_OK
    ) {
        savedBackgroundGroupVolume = savedGameMusicVolume;
    }

    engine->m_musicVolume = 0.0f;

    engine->m_backgroundMusicChannel->setVolume(0.0f);

    gameMusicMuted = true;
}

void restoreGameMusic() {
    if (!gameMusicMuted)
        return;

    auto* engine = getAudioEngine();

    if (engine) {
        engine->m_musicVolume = savedGameMusicVolume;

        if (engine->m_backgroundMusicChannel) {
            engine->m_backgroundMusicChannel->setVolume(
                savedBackgroundGroupVolume
            );
        }
    }

    gameMusicMuted = false;
}

void stopChannel() {
    if (!currentChannel)
        return;

    currentChannel->stop();
    currentChannel = nullptr;
}

void retireSound(FMOD::Sound*& sound) {
    if (!sound)
        return;

    FMOD_OPENSTATE state{};

    auto result = sound->getOpenState(
        &state,
        nullptr,
        nullptr,
        nullptr
    );

    if (
        result == FMOD_OK &&
        (
            state == FMOD_OPENSTATE_READY ||
            state == FMOD_OPENSTATE_ERROR
        )
    ) {
        sound->release();
    }
    else {
        retiredSounds.push_back(sound);
    }

    sound = nullptr;
}

void updateRetiredSounds() {
    for (size_t i = 0; i < retiredSounds.size();) {
        auto* sound = retiredSounds[i];

        FMOD_OPENSTATE state{};

        auto result = sound->getOpenState(
            &state,
            nullptr,
            nullptr,
            nullptr
        );

        if (result != FMOD_OK) {
            ++i;
            continue;
        }

        if (
            state == FMOD_OPENSTATE_READY ||
            state == FMOD_OPENSTATE_ERROR
        ) {
            sound->release();

            retiredSounds.erase(
                retiredSounds.begin() + i
            );
        }
        else {
            ++i;
        }
    }
}

} // namespace

bool initialize() {
    if (musicGroup)
        return true;

    auto* engine = getAudioEngine();

    if (!engine || !engine->m_system) {
        log::error(
            "OBSJukebox Android: FMOD system is unavailable."
        );

        return false;
    }

    if (!engine->m_backgroundMusicChannel) {
        log::error(
            "OBSJukebox Android: Background music group is unavailable."
        );

        return false;
    }

    auto result = engine->m_system->createChannelGroup(
        "OBSJukeboxMusic",
        &musicGroup
    );

    if (result != FMOD_OK || !musicGroup) {
        log::error(
            "OBSJukebox Android: Could not create music channel group: {}",
            static_cast<int>(result)
        );

        musicGroup = nullptr;
        return false;
    }

    musicGroup->setVolume(1.0f);

    log::info(
        "OBSJukebox Android: Music playback initialized."
    );

    return true;
}

bool play(std::string const& path, float volume) {
    if (path.empty()) {
        log::warn(
            "OBSJukebox Android: Cannot play an empty music path."
        );

        return false;
    }

    stop();

    if (!initialize())
        return false;

    auto* engine = getAudioEngine();

    if (!engine || !engine->m_system)
        return false;

    currentVolume = sanitizeVolume(volume);

    auto result = engine->m_system->createStream(
        path.c_str(),
        FMOD_DEFAULT | FMOD_LOOP_NORMAL | FMOD_NONBLOCKING,
        nullptr,
        &currentSound
    );

    if (result != FMOD_OK || !currentSound) {
        log::error(
            "OBSJukebox Android: Stream creation failed: {}",
            static_cast<int>(result)
        );

        currentSound = nullptr;
        stop();

        return false;
    }

    log::info(
        "OBSJukebox Android: Music stream loading: {}",
        path
    );

    update();

    return true;
}

void update() {
    updateRetiredSounds();

    if (!currentSound || currentChannel)
        return;

    auto* engine = getAudioEngine();

    if (!engine || !engine->m_system || !musicGroup)
        return;

    FMOD_OPENSTATE state{};
    FMOD_RESULT loadingError = FMOD_OK;

    auto result = currentSound->getOpenState(
        &state,
        nullptr,
        nullptr,
        &loadingError
    );

    if (result != FMOD_OK) {
        log::error(
            "OBSJukebox Android: Could not check stream loading state: {}",
            static_cast<int>(result)
        );

        retireSound(currentSound);
        restoreGameMusic();

        return;
    }

    if (state == FMOD_OPENSTATE_ERROR) {
        log::error(
            "OBSJukebox Android: Music stream loading failed: {}",
            static_cast<int>(loadingError)
        );

        currentSound->release();
        currentSound = nullptr;

        restoreGameMusic();

        return;
    }

    if (state != FMOD_OPENSTATE_READY)
        return;

    muteGameMusic();

    result = engine->m_system->playSound(
        currentSound,
        musicGroup,
        false,
        &currentChannel
    );

    if (result != FMOD_OK || !currentChannel) {
        log::error(
            "OBSJukebox Android: Music playback failed: {}",
            static_cast<int>(result)
        );

        currentChannel = nullptr;

        retireSound(currentSound);
        restoreGameMusic();

        return;
    }

    currentChannel->setVolume(currentVolume);

    log::info(
        "OBSJukebox Android: OBS music playback started!"
    );
}

void stop() {
    stopChannel();

    retireSound(currentSound);

    if (musicGroup) {
        musicGroup->release();
        musicGroup = nullptr;
    }

    restoreGameMusic();

    log::info(
        "OBSJukebox Android: Music playback stopped."
    );
}

void setVolume(float volume) {
    currentVolume = sanitizeVolume(volume);

    if (currentChannel) {
        currentChannel->setVolume(currentVolume);
    }
}

bool isPlaying() {
    if (!currentChannel)
        return false;

    bool playing = false;

    auto result = currentChannel->isPlaying(&playing);

    return result == FMOD_OK && playing;
}

} // namespace separate_song::music_playback

