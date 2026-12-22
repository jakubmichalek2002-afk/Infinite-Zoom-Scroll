#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <map>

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
    struct Fields {
        std::map<int, CCPoint> fingers; // fingers on the screen
        float startDistance = 0.f;      // space between 2 fingers at the start
        float startZoom = 1.f;          // zoom at the start
    };

    float fingerDistance() {
        auto first = m_fields->fingers.begin();
        auto second = std::next(first);
        return ccpDistance(first->second, second->second);
    }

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

    // A finger touches the screen
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) {
        bool used = EditorUI::ccTouchBegan(touch, event);
        if (used) {
            m_fields->fingers[touch->getID()] = touch->getLocation();
            if (m_fields->fingers.size() == 2) {
                m_fields->startDistance = this->fingerDistance();
                m_fields->startZoom = m_editorLayer->m_objectLayer->getScale();
            }
        }
        return used;
    }

    // A finger moves
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        EditorUI::ccTouchMoved(touch, event);

        auto found = m_fields->fingers.find(touch->getID());
        if (found == m_fields->fingers.end()) return;
        found->second = touch->getLocation();

        // 2 fingers = zoom. This goes over the game's limit.
        if (m_fields->fingers.size() == 2 && m_fields->startDistance > 0.f) {
            float change = this->fingerDistance() / m_fields->startDistance;
            this->updateZoom(m_fields->startZoom * change);
        }
    }

    // A finger leaves the screen
    void ccTouchEnded(CCTouch* touch, CCEvent* event) {
        m_fields->fingers.erase(touch->getID());
        EditorUI::ccTouchEnded(touch, event);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) {
        m_fields->fingers.erase(touch->getID());
        EditorUI::ccTouchCancelled(touch, event);
    }
};
