
#include "AndroidManager.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace obsjukebox {
namespace android {

bool AndroidManager::initialize() {
    if (m_initialized.load())
        return true;

    float music = Mod::get()->getSavedValue<float>(
        "obs-music-volume", 1.0f
    );

    float effects = Mod::get()->getSavedValue<float>(
        "obs-effects-volume", 1.0f
    );

    if (!std::isfinite(music))
        music = 1.0f;

    if (!std::isfinite(effects))
        effects = 1.0f;

    m_mode.store(AudioMode::Game);

    m_musicVolume.store(
        std::clamp(music, 0.0f, 1.0f)
    );

    m_effectsVolume.store(
        std::clamp(effects, 0.0f, 1.0f)
    );

    m_initialized.store(true);

    return true;
}

void AndroidManager::shutdown() {
    m_initialized.store(false);
}

bool AndroidManager::isInitialized() const {
    return m_initialized.load();
}

void AndroidManager::setMode(AudioMode mode) {
    m_mode.store(mode);
}

AudioMode AndroidManager::getMode() const {
    return m_mode.load();
}

void AndroidManager::toggleMode() {
    setMode(
        getMode() == AudioMode::Game
            ? AudioMode::OBS
            : AudioMode::Game
    );
}

void AndroidManager::setMusicVolume(float volume) {
    if (!std::isfinite(volume))
        return;

    volume = std::clamp(volume, 0.0f, 1.0f);

    m_musicVolume.store(volume);

    Mod::get()->setSavedValue(
        "obs-music-volume", volume
    );
}

float AndroidManager::getMusicVolume() const {
    return m_musicVolume.load();
}

void AndroidManager::setEffectsVolume(float volume) {
    if (!std::isfinite(volume))
        return;

    volume = std::clamp(volume, 0.0f, 1.0f);

    m_effectsVolume.store(volume);

    Mod::get()->setSavedValue(
        "obs-effects-volume", volume
    );
}

float AndroidManager::getEffectsVolume() const {
    return m_effectsVolume.load();
}

AndroidManager& getAndroidManager() {
    static AndroidManager manager;
    return manager;
}

} // namespace android
} // namespace obsjukebox
