
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

static SliderThumb* thumbOf(Slider* slider) {
    if (!slider || !slider->m_touchLogic)
        return nullptr;

    return slider->m_touchLogic->m_thumb;
}

class $modify(VisualGameButton, PauseLayer) {

    struct Fields {
        bool obsMode = false;

        Ref<Slider> music;
        Ref<Slider> effects;

        Ref<CCSprite> musicIcon;
        Ref<CCSprite> effectsIcon;

        ButtonSprite* button = nullptr;
    };

    void customSetup() {
        PauseLayer::customSetup();

        auto fields = m_fields.self();

        // Find the original pause menu elements.
        fields->music = typeinfo_cast<Slider*>(
            getChildByIDRecursive("music-slider")
        );

        fields->effects = typeinfo_cast<Slider*>(
            getChildByIDRecursive("sfx-slider")
        );

        fields->musicIcon = typeinfo_cast<CCSprite*>(
            getChildByIDRecursive("music-icon")
        );

        fields->effectsIcon = typeinfo_cast<CCSprite*>(
            getChildByIDRecursive("sfx-icon")
        );

        if (!fields->music || !fields->effects)
            return;

        if (fields->music->getParent() !=
            fields->effects->getParent())
            return;

        if (!thumbOf(fields->music) ||
            !thumbOf(fields->effects))
            return;

        auto play = getChildByIDRecursive("play-button");

        if (!play)
            return;

        // Use the sliders' actual parent.
        auto layer = fields->music->getParent();

        auto menu = CCMenu::create();

        if (!menu)
            return;

        menu->setID("visual-game-button-menu");
        menu->setPosition(ccp(0, 0));

        // Original OBS Jukebox button dimensions.
        fields->button = ButtonSprite::create(
            "Game",
            54,
            true,
            "bigFont.fnt",
            "GJ_button_01.png",
            22,
            0.45f
        );

        if (!fields->button)
            return;

        auto button = CCMenuItemSpriteExtra::create(
            fields->button,
            this,
            menu_selector(VisualGameButton::onToggle)
        );

        if (!button)
            return;

        button->setID("visual-game-button");

        // Calculate the bottom of the Play button
        // in the sliders' parent's coordinate system.
        auto playBox = play->boundingBox();

        float playBottom = layer->convertToNodeSpace(
            play->getParent()->convertToWorldSpace(
                ccp(playBox.getMinX(), playBox.getMinY())
            )
        ).y;

        // Calculate the top of each slider thumb.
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

        // Make enough room for the button.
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

        if (fields->musicIcon)
            fields->musicIcon->setPositionY(
                fields->musicIcon->getPositionY() - shift
            );

        if (fields->effectsIcon)
            fields->effectsIcon->setPositionY(
                fields->effectsIcon->getPositionY() - shift
            );

        // Center the button between the sliders,
        // directly underneath the Play button.
        button->setPosition(
            ccp(
                (fields->music->getPositionX() +
                 fields->effects->getPositionX()) / 2.f,

                (playBottom + thumbTop - shift) / 2.f
            )
        );

        menu->addChild(button);
        layer->addChild(menu, 10);

        log::info("Visual Game Button successfully created!");
    }

    void onToggle(CCObject*) {
        auto fields = m_fields.self();

        fields->obsMode = !fields->obsMode;

        if (!fields->button)
            return;

        fields->button->setString(
            fields->obsMode ? "OBS" : "Game"
        );

        auto color = fields->obsMode
            ? ccc3(120, 210, 255)
            : ccc3(255, 255, 255);

        fields->button->setColor(color);
    }
};
