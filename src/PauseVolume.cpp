
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "AndroidManager.hpp"

#include <algorithm>

using namespace geode::prelude;
using namespace obsjukebox::android;

struct SliderCallback {
    CCObject* target = nullptr;
    SEL_MenuHandler selector = nullptr;
};

static SliderThumb* thumbOf(Slider* slider) {
    return slider && slider->m_touchLogic
        ? slider->m_touchLogic->m_thumb
        : nullptr;
}

static SliderCallback callbackOf(Slider* slider) {
    auto thumb = thumbOf(slider);

    if (!thumb)
        return {};

    return {
        thumb->m_pListener,
        thumb->m_pfnSelector
    };
}

static void retarget(
    Slider* slider,
    SliderCallback callback
) {
    auto thumb = thumbOf(slider);

    if (!thumb)
        return;

    thumb->setTarget(
        callback.target,
        callback.selector
    );
}

class $modify(ObsJukeboxPauseVolume, PauseLayer) {
    struct Fields {
        bool obs = false;

        Ref<Slider> music;
        Ref<Slider> effects;

        Ref<CCSprite> musicIcon;
        Ref<CCSprite> effectsIcon;

        SliderCallback gameMusic;
        SliderCallback gameEffects;

        ButtonSprite* button = nullptr;
    };

    void applyMode(bool obs) {
        auto fields = m_fields.self();

        if (!fields->button ||
            !fields->music ||
            !fields->effects)
            return;

        fields->obs = obs;

        auto& manager = getAndroidManager();
        auto audio = FMODAudioEngine::sharedEngine();

        fields->button->setString(
            obs ? "OBS" : "Game"
        );

        auto color = obs
            ? ccc3(120, 210, 255)
            : ccc3(255, 255, 255);

        fields->button->setColor(color);

        if (fields->musicIcon)
            fields->musicIcon->setColor(color);

        if (fields->effectsIcon)
            fields->effectsIcon->setColor(color);

        if (obs) {
            fields->music->setValue(
                manager.getMusicVolume()
            );

            fields->effects->setValue(
                manager.getEffectsVolume()
            );

            retarget(
                fields->music,
                {
                    this,
                    menu_selector(
                        ObsJukeboxPauseVolume::onObsMusic
                    )
                }
            );

            retarget(
                fields->effects,
                {
                    this,
                    menu_selector(
                        ObsJukeboxPauseVolume::onObsEffects
                    )
                }
            );
        }
        else {
            fields->music->setValue(
                audio->getBackgroundMusicVolume()
            );

            fields->effects->setValue(
                audio->m_sfxVolume
            );

            retarget(
                fields->music,
                fields->gameMusic
            );

            retarget(
                fields->effects,
                fields->gameEffects
            );
        }

        fields->music->updateBar();
        fields->effects->updateBar();
    }

    void customSetup() {
        PauseLayer::customSetup();

        auto fields = m_fields.self();

        fields->music =
            typeinfo_cast<Slider*>(
                getChildByIDRecursive("music-slider")
            );

        fields->effects =
            typeinfo_cast<Slider*>(
                getChildByIDRecursive("sfx-slider")
            );

        fields->musicIcon =
            typeinfo_cast<CCSprite*>(
                getChildByIDRecursive("music-icon")
            );

        fields->effectsIcon =
            typeinfo_cast<CCSprite*>(
                getChildByIDRecursive("sfx-icon")
            );

        if (!fields->music || !fields->effects)
            return;

        if (fields->music == fields->effects)
            return;

        if (!thumbOf(fields->music) ||
            !thumbOf(fields->effects))
            return;

        auto play = getChildByIDRecursive("play-button");

        if (!play)
            return;

        // Save the original Game slider callbacks.
        fields->gameMusic = callbackOf(fields->music);
        fields->gameEffects = callbackOf(fields->effects);

        auto layer = fields->music->getParent();

        auto menu = CCMenu::create();

        menu->setID("obs-volume-menu"_spr);
        menu->setPosition(ccp(0, 0));

        fields->button = ButtonSprite::create(
            "Game",
            54,
            true,
            "bigFont.fnt",
            "GJ_button_01.png",
            22,
            .45f
        );

        auto button = CCMenuItemSpriteExtra::create(
            fields->button,
            this,
            menu_selector(
                ObsJukeboxPauseVolume::onVolumeTarget
            )
        );

        button->setID("volume-target-toggle"_spr);

        auto playBox = play->boundingBox();

        float playBottom =
            layer->convertToNodeSpace(
                play->getParent()->convertToWorldSpace(
                    ccp(
                        playBox.getMinX(),
                        playBox.getMinY()
                    )
                )
            ).y;

        auto thumbTopOf = [layer](Slider* slider) {
            auto thumb = thumbOf(slider);
            auto box = thumb->boundingBox();

            return layer->convertToNodeSpace(
                thumb->getParent()->convertToWorldSpace(
                    ccp(box.getMinX(), box.getMaxY())
                )
            ).y;
        };

        float thumbTop = std::max(
            thumbTopOf(fields->music),
            thumbTopOf(fields->effects)
        );

        float margin = 2.f;

        float shift = std::max(
            0.f,
            button->getScaledContentSize().height
                + 2.f * margin
                - (playBottom - thumbTop)
        );

        fields->music->setPositionY(
            fields->music->getPositionY() - shift
        );

        fields->effects->setPositionY(
            fields->effects->getPositionY() - shift
        );

        if (fields->musicIcon) {
            fields->musicIcon->setPositionY(
                fields->musicIcon->getPositionY() - shift
            );
        }

        if (fields->effectsIcon) {
            fields->effectsIcon->setPositionY(
                fields->effectsIcon->getPositionY() - shift
            );
        }

        button->setPosition(
            ccp(
                (
                    fields->music->getPositionX() +
                    fields->effects->getPositionX()
                ) / 2.f,
                (playBottom + thumbTop - shift) / 2.f
            )
        );

        menu->addChild(button);
        layer->addChild(menu, 10);

        // Restore the previously selected mode.
        auto currentMode = getAndroidManager().getMode();

        applyMode(currentMode == AudioMode::OBS);
    }

    void onVolumeTarget(CCObject*) {
        auto& manager = getAndroidManager();

        // Read the actual current mode, not a fresh local default.
        bool nextObs =
            manager.getMode() != AudioMode::OBS;

        manager.setMode(
            nextObs
                ? AudioMode::OBS
                : AudioMode::Game
        );

        applyMode(nextObs);
    }

    void onObsMusic(CCObject*) {
        getAndroidManager().setMusicVolume(
            m_fields->music->getValue()
        );
    }

    void onObsEffects(CCObject*) {
        getAndroidManager().setEffectsVolume(
            m_fields->effects->getValue()
        );
    }
};
