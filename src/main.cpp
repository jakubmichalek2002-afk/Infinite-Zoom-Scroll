#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>

using namespace geode::prelude;

// The smallest and biggest zoom. 1.0 is normal size.
constexpr float MIN_ZOOM = 0.001f;
constexpr float MAX_ZOOM = 1000.f;

// How much one button tap zooms. You can change it in the mod settings.
static float zoomSpeed() {
    return static_cast<float>(Mod::get()->getSettingValue<double>("zoom-speed"));
}

// $modify changes the game's editor buttons and zoom
class $modify(InfiniteZoomUI, EditorUI) {
    // The game calls this to zoom. We replace it to remove the limit.
    void updateZoom(float newZoom) {
        auto level = m_editorLayer->m_objectLayer; // all your blocks
        auto screen = CCDirector::get()->getWinSize();
        CCPoint middle = { screen.width / 2, screen.height / 2 };

        // 1. Remember which spot of the level is in the middle
        CCPoint spot = level->convertToNodeSpace(middle);

        // 2. Zoom
        level->setScale(std::clamp(newZoom, MIN_ZOOM, MAX_ZOOM));

        // 3. Move the level so that spot is in the middle again
        CCPoint spotNow = level->convertToWorldSpace(spot);
        auto parent = level->getParent();
        CCPoint move = parent->convertToNodeSpace(middle) - parent->convertToNodeSpace(spotNow);
        level->setPosition(level->getPosition() + move);

        this->updateSlider();
    }

    // The + button
    void zoomIn(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() * zoomSpeed());
    }

    // The - button
    void zoomOut(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() / zoomSpeed());
    }
};
