
#include "AndroidManager.hpp"

#include <algorithm>
#include <cmath>

namespace obsjukebox {
namespace android {

bool AndroidManager::initialize() {
    if (m_initialized.load())
        return true;

    m_mode.store(AudioMode::Game);
    m_musicVolume.store(1.0f);
    m_effectsVolume.store(1.0f);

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
    AudioMode current = getMode();

    setMode(
        current == AudioMode::Game
            ? AudioMode::OBS
            : AudioMode::Game
    );
}

void AndroidManager::setMusicVolume(float volume) {
    if (!std::isfinite(volume))
        return;

    m_musicVolume.store(
        std::clamp(volume, 0.0f, 1.0f)
    );
}

float AndroidManager::getMusicVolume() const {
    return m_musicVolume.load();
}

void AndroidManager::setEffectsVolume(float volume) {
    if (!std::isfinite(volume))
        return;

    m_effectsVolume.store(
        std::clamp(volume, 0.0f, 1.0f)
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
