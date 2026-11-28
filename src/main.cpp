#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

namespace {
    bool obsMode = false;
}

class $modify(GameButtonPauseLayer, PauseLayer) {

    bool init(bool isPaused) {
        if (!PauseLayer::init(isPaused))
            return false;

        auto sprite = ButtonSprite::create(
            "Game", 120, true,
            "bigFont.fnt", "GJ_button_04.png", 30.f, 0.55f
        );

        if (!sprite)
            return true;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(GameButtonPauseLayer::onGameButton)
        );

        auto leftMenu = typeinfo_cast<CCMenu*>(
            this->getChildByID("left-button-menu")
        );

        if (leftMenu) {
            leftMenu->addChild(button);
            leftMenu->updateLayout();
        } else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto menu = CCMenu::create();

            menu->setPosition(
                winSize.width * 0.15f,
                winSize.height * 0.5f
            );

            menu->addChild(button);
            this->addChild(menu, 10);
        }

        return true;
    }

    void onGameButton(CCObject* sender) {
        obsMode = !obsMode;

        auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(sender);

        if (button) {
            auto sprite = typeinfo_cast<ButtonSprite*>(
                button->getNormalImage()
            );

            if (sprite) {
                sprite->setString(obsMode ? "OBS" : "Game");
            }
        }
    }
};
