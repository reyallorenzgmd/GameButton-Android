
#include "OBSRowControl.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/utils/cocos.hpp>

#include <jukebox/ui/list/nong_cell.hpp>

#include <algorithm>
#include <utility>

using namespace geode::prelude;

namespace separate_song::obs_row_control {

namespace {

// When OBS is selected, we call Jukebox's normal Game-selection callback
// on the default row. That callback must not clear the OBS selection we are
// in the middle of setting.
bool selectingDefaultForOBS = false;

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

    static bool isActive(jukebox::NongCell* cell) {
        return cell->*(&CellAccess::m_isActive);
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

    // m_onSelect is public in Jukebox 3.9.0.
    static auto& onSelect(jukebox::NongCellUI* ui) {
        return ui->m_onSelect;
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

// Update Jukebox's Game checkmark independently from the OBS checkmark.
// Jukebox 3.9.0 exposes m_isSelected and build() for this purpose.
void setGameVisualSelected(
    jukebox::NongCell* cell,
    bool selected
) {
    if (!cell)
        return;

    auto ui = CellAccess::ui(cell);
    if (!ui)
        return;

    if (ui->m_isSelected == selected)
        return;

    ui->m_isSelected = selected;
    ui->build();
}

void storeOBSSelection(jukebox::NongCell* cell) {
    auto ui = CellAccess::ui(cell);
    if (!ui)
        return;

    auto data = getSelections();
    auto key = std::to_string(CellAccess::songID(cell));

    data[key] = matjson::makeObject({
        {"uid", CellAccess::uniqueID(cell)},
        {"name", ui->m_songName},
        {"path", ""},
        {"offset", 0},
        {"original", CellAccess::isDefault(cell)}
    });

    Mod::get()->setSavedValue("obs-selections", data);
}

bool clearOBSSelection(int songID) {
    auto data = getSelections();
    auto key = std::to_string(songID);

    if (!data.contains(key))
        return false;

    data.erase(key);
    Mod::get()->setSavedValue("obs-selections", data);
    return true;
}

bool gameButtonShown(jukebox::NongCellUI* ui) {
    auto button = UIAccess::selected(ui);
    return button && button->isVisible();
}

// The default row is always inserted into Jukebox's single-song list,
// including while its search box filters the other NONG rows.
jukebox::NongCell* findDefaultCell(jukebox::NongCell* cell) {
    if (!cell)
        return nullptr;

    auto parent = cell->getParent();
    if (!parent)
        return nullptr;

    int const id = CellAccess::songID(cell);

    for (auto child : CCArrayExt<CCNode*>(parent->getChildren())) {
        auto candidate = typeinfo_cast<jukebox::NongCell*>(child);
        if (!candidate)
            continue;

        if (CellAccess::songID(candidate) == id &&
            CellAccess::isDefault(candidate)) {
            return candidate;
        }
    }

    return nullptr;
}

bool selectDefaultGameSong(jukebox::NongCell* cell) {
    auto defaultCell = findDefaultCell(cell);
    if (!defaultCell) {
        log::warn(
            "OBSJukebox Android: Could not find Jukebox's default row for song {}.",
            CellAccess::songID(cell)
        );
        return false;
    }

    auto ui = CellAccess::ui(defaultCell);
    if (!ui)
        return false;

    auto& callback = UIAccess::onSelect(ui);
    if (!callback)
        return false;

    bool const previous = selectingDefaultForOBS;
    selectingDefaultForOBS = true;
    callback();
    selectingDefaultForOBS = previous;

    return true;
}

class OBSRowControl;
void refreshRowsForSong(jukebox::NongCell* source);

class OBSRowControl : public CCNode {
    jukebox::NongCell* m_cell = nullptr;
    jukebox::NongCellUI* m_hookedUI = nullptr;

    Ref<CCMenuItemSpriteExtra> m_checkbox;

    CCSprite* m_sprite = nullptr;
    geode::Label* m_gameLabel = nullptr;
    geode::Label* m_obsLabel = nullptr;

    bool m_checked = false;

    void installGameSelectionHook(jukebox::NongCellUI* ui) {
        if (!ui || m_hookedUI == ui)
            return;

        auto& callback = UIAccess::onSelect(ui);
        if (!callback)
            return;

        // Geode's Function is move-only, so move Jukebox's original callback
        // into our wrapper instead of copying it.
        auto original = std::move(callback);
        auto* cell = m_cell;

        callback = [cell, original = std::move(original)]() mutable {
            // Keep Jukebox's real Game-selection behavior intact.
            original();

            // A user-selected Game NONG clears OBS mode.
            // The default switch triggered by the OBS button is exempt.
            if (cell &&
                !selectingDefaultForOBS &&
                CellAccess::isActive(cell)) {

                bool const cleared =
                    clearOBSSelection(CellAccess::songID(cell));

                // Explicitly restore the Game checkmark when Game is
                // selected on the original/default music row.
                if (CellAccess::isDefault(cell)) {
                    setGameVisualSelected(cell, true);
                }

                if (cleared || CellAccess::isDefault(cell)) {
                    refreshRowsForSong(cell);
                }
            }
        };

        m_hookedUI = ui;
    }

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

        control->m_sprite = CCSprite::createWithSpriteFrameName(
            "GJ_checkOff_001.png"
        );

        if (!control->m_sprite)
            return nullptr;

        control->m_sprite->setScale(.7f);

        control->m_checkbox = CCMenuItemSpriteExtra::create(
            control->m_sprite,
            control,
            menu_selector(OBSRowControl::onSelect)
        );

        if (!control->m_checkbox)
            return nullptr;

        control->m_checkbox->setID("checkbox"_spr);
        control->m_checkbox->setContentSize({30.f, 30.f});
        control->m_sprite->setPosition({15.f, 15.f});

        control->m_gameLabel = geode::Label::create(
            "Game", "bigFont.fnt"
        );
        control->m_gameLabel->setID("game-label"_spr);
        control->m_gameLabel->setScale(.25f);
        control->addChild(control->m_gameLabel);

        control->m_obsLabel = geode::Label::create(
            "OBS", "bigFont.fnt"
        );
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

        // Keep the Game hook installed even if Jukebox rebuilds the row UI.
        installGameSelectionHook(ui);

        auto menu = UIAccess::buttons(ui);
        if (m_checkbox->getParent() == menu &&
            m_checkbox->isVisible() == gameButtonShown(ui)) {
            return;
        }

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

        // Tapping an already-selected OBS option turns OBS mode off.
        if (isSelected(m_cell)) {
            if (clearOBSSelection(CellAccess::songID(m_cell))) {
                // If OBS was selected on original music, restore its
                // independent Game checkmark as well.
                if (CellAccess::isDefault(m_cell)) {
                    setGameVisualSelected(m_cell, true);
                }

                refreshRowsForSong(m_cell);
            }
            return;
        }

        // Custom OBS NONGs keep the existing behavior:
        // select the original Game song first.
        //
        // When OBS is selected on the original music itself, do NOT
        // trigger Jukebox's Game-selection callback. The Game and OBS
        // selections must remain independent.
        if (!CellAccess::isDefault(m_cell)) {
            if (!selectDefaultGameSong(m_cell))
                return;
        }

        storeOBSSelection(m_cell);

        // OBS on original music means the OBS check is on and the
        // Game check is off, without changing Jukebox's active Game song.
        if (CellAccess::isDefault(m_cell)) {
            setGameVisualSelected(m_cell, false);
        }

        refreshRowsForSong(m_cell);
    }

    void sync(jukebox::NongCellUI* ui, bool checked) {
        if (!ui || !m_checkbox)
            return;

        installGameSelectionHook(ui);

        // Persisted OBS selection on the original row must also restore
        // the independent Game visual state when the list is reopened.
        if (checked && CellAccess::isDefault(m_cell)) {
            setGameVisualSelected(m_cell, false);
        }

        // build() may rebuild the menu, so retrieve its controls afterward.
        ui = CellAccess::ui(m_cell);
        if (!ui)
            return;

        auto menu = UIAccess::buttons(ui);
        auto gameCheck = UIAccess::selected(ui);
        if (!menu || !gameCheck)
            return;

        bool const shown = gameButtonShown(ui);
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

            float const widen = m_checkbox->getContentWidth() + 5.f;
            menu->setContentWidth(menu->getContentWidth() + widen);

            if (auto info = UIAccess::songInfo(ui)) {
                info->setContentWidth(std::max(
                    0.f,
                    info->getContentWidth() - widen
                ));
                info->updateLayout();
            }

            relayout = true;
        }

        if (relayout) {
            menu->updateLayout();

            m_gameLabel->setPosition(
                convertToNodeSpace(
                    menu->convertToWorldSpace(gameCheck->getPosition())
                ) + CCPoint{0, -23}
            );
            m_gameLabel->setVisible(shown);

            m_obsLabel->setPosition(
                convertToNodeSpace(
                    menu->convertToWorldSpace(m_checkbox->getPosition())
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

void refreshRowsForSong(jukebox::NongCell* source) {
    if (!source)
        return;

    auto parent = source->getParent();
    if (!parent)
        return;

    int const id = CellAccess::songID(source);

    for (auto child : CCArrayExt<CCNode*>(parent->getChildren())) {
        auto cell = typeinfo_cast<jukebox::NongCell*>(child);
        if (!cell || CellAccess::songID(cell) != id)
            continue;

        auto control = typeinfo_cast<OBSRowControl*>(
            cell->getChildByID("control"_spr)
        );
        auto ui = CellAccess::ui(cell);

        if (control && ui)
            control->sync(ui, isSelected(cell));
    }
}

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

        if (dependency->getVersion().toNonVString() != JUKEBOX_VERSION)
            return;

        if (auto cell = typeinfo_cast<jukebox::NongCell*>(this)) {
            separate_song::obs_row_control::paintRow(cell);
        }
    }
};
