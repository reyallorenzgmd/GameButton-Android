
#pragma once

#include <atomic>

namespace obsjukebox {
namespace android {

enum class AudioMode {
    Game,
    OBS
};

class AndroidManager {
public:
    // Initialize and shut down the manager
    bool initialize();
    void shutdown();

    // Manager status
    bool isInitialized() const;

    // Audio mode
    void setMode(AudioMode mode);
    AudioMode getMode() const;
    void toggleMode();

    // Music volume
    void setMusicVolume(float volume);
    float getMusicVolume() const;

    // Sound effects volume
    void setEffectsVolume(float volume);
    float getEffectsVolume() const;

private:
    std::atomic<bool> m_initialized{false};

    std::atomic<AudioMode> m_mode{AudioMode::Game};

    std::atomic<float> m_musicVolume{1.0f};
    std::atomic<float> m_effectsVolume{1.0f};
};

// Access the Android audio manager
AndroidManager& getAndroidManager();

} // namespace android
} // namespace obsjukebox
