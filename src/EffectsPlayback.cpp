
#include <Geode/Geode.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>

#include <string>

#include "AndroidManager.hpp"
#include "ObsVolume.hpp"

using namespace geode::prelude;
using namespace obsjukebox::android;

class $modify(SeparateSongEffectsPlayback, FMODAudioEngine) {
    int playEffectAdvanced(
        std::string path,
        float speed,
        float unknown,
        float volume,
        float pitch,
        bool fastFourierTransform,
        bool reverb,
        int startMillis,
        int endMillis,
        int fadeIn,
        int fadeOut,
        bool loopEnabled,
        int effectID,
        bool override,
        bool noPreload,
        int channelID,
        int uniqueID,
        float minInterval,
        int sfxGroup
    ) {
        auto& manager = getAndroidManager();

        bool const obsMode =
            manager.getMode() == AudioMode::OBS;

        float const saved = m_sfxVolume;

        if (obsMode) {
            m_sfxVolume = 1.0f;

            volume *= separate_song::obs_volume::effects();
        }

        auto id = FMODAudioEngine::playEffectAdvanced(
            path,
            speed,
            unknown,
            volume,
            pitch,
            fastFourierTransform,
            reverb,
            startMillis,
            endMillis,
            fadeIn,
            fadeOut,
            loopEnabled,
            effectID,
            override,
            noPreload,
            channelID,
            uniqueID,
            minInterval,
            sfxGroup
        );

        m_sfxVolume = saved;

        return id;
    }
};
