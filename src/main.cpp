
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/utils/NodeIDs.hpp>

using namespace geode::prelude;

class $modify(GameButtonPauseLayer, PauseLayer) {

    struct Fields {
        bool obsMode = false;
    };

    void customSetup() {
        PauseLayer::customSetup();

        // Ensure PauseLayer node IDs are available.
        NodeIDs::get()->provide(this);

        auto musicSlider = this->getChildByID("music-slider");
        auto sfxSlider = this->getChildByID("sfx-slider");

        if (!musicSlider || !sfxSlider) {
            log::warn("Game Button: Could not find both sliders!");
            return;
        }

        // Calculate the midpoint between the sliders.
        auto musicPos = musicSlider->getPosition();
        auto sfxPos = sfxSlider->getPosition();

        CCPoint buttonPos = ccp(
            (musicPos.x + sfxPos.x) / 2.f,
            (musicPos.y + sfxPos.y) / 2.f
        );

        auto sprite = ButtonSprite::create(
            "Game", 120, true,
            "bigFont.fnt", "GJ_button_04.png", 30.f, 0.55f
        );

        if (!sprite)
            return;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(GameButtonPauseLayer::onGameButton)
        );

        if (!button)
            return;

        auto menu = CCMenu::create();

        if (!menu)
            return;

        menu->setID("game-button-menu");
        menu->setPosition(buttonPos);
        menu->addChild(button);

        this->addChild(menu, 20);

        log::info("Game Button successfully created!");
    }

    void onGameButton(CCObject* sender) {
        m_fields->obsMode = !m_fields->obsMode;

        auto button =
            typeinfo_cast<CCMenuItemSpriteExtra*>(sender);

        if (!button)
            return;

        auto sprite =
            typeinfo_cast<ButtonSprite*>(button->getNormalImage());

        if (sprite) {
            sprite->setString(
                m_fields->obsMode ? "OBS" : "Game"
            );
        }
    }
};
