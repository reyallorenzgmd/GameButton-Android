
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

        NodeIDs::provideFor(this);

        auto centerMenu = this->getChildByID("center-button-menu");

        if (!centerMenu) {
            log::warn("Game Button: Center menu not found!");
            return;
        }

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

        button->setID("game-button");
        centerMenu->addChild(button);
        centerMenu->updateLayout();

        log::info("Game Button: Added to center menu!");
    }

    void onGameButton(CCObject* sender) {
        m_fields->obsMode = !m_fields->obsMode;

        auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(sender);
        if (!button)
            return;

        auto sprite = typeinfo_cast<ButtonSprite*>(
            button->getNormalImage()
        );

        if (sprite) {
            sprite->setString(
                m_fields->obsMode ? "OBS" : "Game"
            );
        }
    }
};
