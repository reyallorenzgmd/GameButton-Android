
#pragma once

#include "AndroidManager.hpp"

#include <algorithm>
#include <cmath>

namespace separate_song::obs_volume {

inline float sanitize(float value) {
    return std::isfinite(value)
        ? std::clamp(value, 0.0f, 1.0f)
        : 1.0f;
}

inline float music() {
    return obsjukebox::android::getAndroidManager()
        .getMusicVolume();
}

inline float effects() {
    return obsjukebox::android::getAndroidManager()
        .getEffectsVolume();
}

inline void setMusic(float value) {
    obsjukebox::android::getAndroidManager()
        .setMusicVolume(sanitize(value));
}

inline void setEffects(float value) {
    obsjukebox::android::getAndroidManager()
        .setEffectsVolume(sanitize(value));
}

} // namespace separate_song::obs_volume
