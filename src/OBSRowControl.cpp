
#include "OBSRowControl.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>

#include <jukebox/ui/list/nong_cell.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace separate_song::obs_row_control {

namespace {

struct CellAccess : jukebox::NongCell {
    static int songID(jukebox::NongCell* cell) {
        return cell->*(&CellAccess::m_songID);
    }

    static std::string uniqueID(jukebox::NongCell* cell) {
        return cell->*(&CellAccess::m_uniqueID);
    }

    static bool isDefault(jukebox::NongCell* cell) {
        return cell->*(&CellAccess::m_isDefault);
    }

    static jukebox::NongCellUI* ui(jukebox::NongCell* cell) {
        return (cell->*(&CellAccess::m_nongCell)).data();
    }
};

struct UIAccess : jukebox::NongCellUI {
    static CCMenu* buttons(jukebox::NongCellUI* ui) {
        return ui->*(&UIAccess::m_buttonsMenu);
    }

    static CCMenuItemSpriteExtra* selected(
        jukebox::NongCellUI* ui
    ) {
        return ui->*(&UIAccess::m_selectButton);
    }

    static CCNode* songInfo(jukebox::NongCellUI* ui) {
        return ui->*(&UIAccess::m_songInfoNode);
    }
};

matjson::Value getSelections() {
    return Mod::get()->getSavedValue<matjson::Value>(
        "obs-selections",
        matjson::Value::object()
    );
}

bool isSelected(jukebox::NongCell* cell) {
    auto data = getSelections();
    auto key = std::to_string(CellAccess::songID(cell));

    if (!data.contains(key))
        return false;

    auto const& entry = data[key];

    auto uid = entry["uid"].asString().unwrapOr("");
    auto original = entry["original"].asBool().unwrapOr(false);

    return uid == CellAccess::uniqueID(cell) ||
        (original && CellAccess::isDefault(cell));
}

void saveSelection(jukebox::NongCell* cell) {
    auto data = getSelections();
    auto key = std::to_string(CellAccess::songID(cell));

    if (isSelected(cell)) {
        data.erase(key);
    }
    else {
        auto ui = CellAccess::ui(cell);

        if (!ui)
            return;

        data[key] = matjson::makeObject({
            {"uid", CellAccess::uniqueID(cell)},
            {"name", ui->m_songName},
            {"path", ""},
            {"offset", 0},
            {"original", CellAccess::isDefault(cell)}
        });
    }

    Mod::get()->setSavedValue("obs-selections", data);
}

bool gameButtonShown(jukebox::NongCellUI* ui) {
    auto button = UIAccess::selected(ui);
    return button && button->isVisible();
}

class OBSRowControl : public CCNode {
    jukebox::NongCell* m_cell = nullptr;

    Ref<CCMenuItemSpriteExtra> m_checkbox;

    CCSprite* m_sprite = nullptr;
    geode::Label* m_gameLabel = nullptr;
    geode::Label* m_obsLabel = nullptr;

    bool m_checked = false;

public:
    static OBSRowControl* create(jukebox::NongCell* cell) {
        auto control = new OBSRowControl();

        if (!control->init()) {
            delete control;
            return nullptr;
        }

        control->autorelease();

        control->m_cell = cell;
        control->setID("control"_spr);
        control->setZOrder(20);

        control->m_sprite =
            CCSprite::createWithSpriteFrameName(
                "GJ_checkOff_001.png"
            );

        if (!control->m_sprite)
            return nullptr;

        control->m_sprite->setScale(.7f);

        control->m_checkbox =
            CCMenuItemSpriteExtra::create(
                control->m_sprite,
                control,
                menu_selector(OBSRowControl::onSelect)
            );

        if (!control->m_checkbox)
            return nullptr;

        control->m_checkbox->setID("checkbox"_spr);
        control->m_checkbox->setContentSize({30.f, 30.f});

        control->m_sprite->setPosition({15.f, 15.f});

        control->m_gameLabel =
            geode::Label::create("Game", "bigFont.fnt");

        control->m_gameLabel->setID("game-label"_spr);
        control->m_gameLabel->setScale(.25f);
        control->addChild(control->m_gameLabel);

        control->m_obsLabel =
            geode::Label::create("OBS", "bigFont.fnt");

        control->m_obsLabel->setID("obs-label"_spr);
        control->m_obsLabel->setScale(.25f);
        control->addChild(control->m_obsLabel);

        control->scheduleUpdate();

        return control;
    }

    void update(float) override {
        if (!m_cell || !m_checkbox)
            return;

        auto ui = CellAccess::ui(m_cell);

        if (!ui)
            return;

        auto menu = UIAccess::buttons(ui);

        if (m_checkbox->getParent() == menu &&
            m_checkbox->isVisible() == gameButtonShown(ui))
            return;

        sync(ui, m_checked);
    }

    void onEnter() override {
        CCNode::onEnter();

        if (m_checkbox)
            m_checkbox->setEnabled(true);
    }

    void onExit() override {
        if (m_checkbox) {
            m_checkbox->setEnabled(false);
            m_checkbox->removeFromParent();
        }

        CCNode::onExit();
    }

    void onSelect(CCObject*) {
        if (!m_cell || !isRunning())
            return;

        saveSelection(m_cell);

        auto ui = CellAccess::ui(m_cell);

        if (ui)
            sync(ui, isSelected(m_cell));
    }

    void sync(jukebox::NongCellUI* ui, bool checked) {
        if (!ui || !m_checkbox)
            return;

        auto menu = UIAccess::buttons(ui);
        auto gameCheck = UIAccess::selected(ui);

        if (!menu || !gameCheck)
            return;

        bool shown = gameButtonShown(ui);
        bool relayout = false;

        if (m_checkbox->getParent() != menu) {
            m_checkbox->removeFromParent();
            menu->insertAfter(m_checkbox.data(), gameCheck);
            relayout = true;
        }

        if (m_checkbox->isVisible() != shown) {
            m_checkbox->setVisible(shown);
            relayout = true;
        }

        if (shown && !menu->getUserFlag("widened"_spr)) {
            menu->setUserFlag("widened"_spr);

            float widen =
                m_checkbox->getContentWidth() + 5.f;

            menu->setContentWidth(
                menu->getContentWidth() + widen
            );

            if (auto info = UIAccess::songInfo(ui)) {
                info->setContentWidth(
                    std::max(
                        0.f,
                        info->getContentWidth() - widen
                    )
                );

                info->updateLayout();
            }

            relayout = true;
        }

        if (relayout) {
            menu->updateLayout();

            m_gameLabel->setPosition(
                convertToNodeSpace(
                    menu->convertToWorldSpace(
                        gameCheck->getPosition()
                    )
                ) + CCPoint{0, -23}
            );

            m_gameLabel->setVisible(shown);

            m_obsLabel->setPosition(
                convertToNodeSpace(
                    menu->convertToWorldSpace(
                        m_checkbox->getPosition()
                    )
                ) + CCPoint{0, -23}
            );

            m_obsLabel->setVisible(shown);
        }

        if (checked != m_checked) {
            m_checked = checked;

            auto frame =
                CCSpriteFrameCache::sharedSpriteFrameCache()
                    ->spriteFrameByName(
                        checked
                            ? "GJ_checkOn_001.png"
                            : "GJ_checkOff_001.png"
                    );

            if (frame)
                m_sprite->setDisplayFrame(frame);

            m_sprite->setPosition({15.f, 15.f});
        }
    }
};

} // namespace

void paintRow(jukebox::NongCell* cell) {
    if (!cell)
        return;

    auto ui = CellAccess::ui(cell);

    if (!ui)
        return;

    auto control = typeinfo_cast<OBSRowControl*>(
        cell->getChildByID("control"_spr)
    );

    if (!control) {
        control = OBSRowControl::create(cell);

        if (!control)
            return;

        cell->addChild(control);
    }

    control->sync(ui, isSelected(cell));
}

} // namespace separate_song::obs_row_control

// Observe Jukebox nodes as they enter the scene.
// Only NongCell rows receive the additional OBS control.
class $modify(OBSJukeboxNode, cocos2d::CCNode) {
    void onEnter() {
        cocos2d::CCNode::onEnter();

        auto dependency =
            Loader::get()->getLoadedMod("fleym.nongd");

        if (!dependency)
            return;

        if (dependency->getVersion().toNonVString()
            != JUKEBOX_VERSION)
            return;

        if (auto cell =
            typeinfo_cast<jukebox::NongCell*>(this)) {
            separate_song::obs_row_control::paintRow(cell);
        }
    }
};
