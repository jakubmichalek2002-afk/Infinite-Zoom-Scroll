#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <map>

using namespace geode::prelude;

// The smallest and biggest zoom. 1.0 is normal size.
constexpr float MIN_ZOOM = 0.0001f;
constexpr float MAX_ZOOM = 100000.f;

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
        CCPoint startSpot;              // level spot between the 2 fingers
        CCLabelBMFont* label = nullptr; // the zoom number
    };

    // Writes the zoom number on the screen
    void showZoom() {
        if (!m_fields->label) {
            auto screen = CCDirector::get()->getWinSize();
            auto label = CCLabelBMFont::create("", "bigFont.fnt");
            label->setScale(.4f);
            label->setPosition({ screen.width / 2, screen.height - 82.f });
            label->setID("zoom-number"_spr);
            this->addChild(label, 100);
            m_fields->label = label;
        }
        float zoom = m_editorLayer->m_objectLayer->getScale();
        m_fields->label->setString(fmt::format("{:.4f}x", zoom).c_str());
    }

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
        this->showZoom();
    }

    // The + button
    void zoomIn(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() * zoomSpeed());
    }

    // The - button
    void zoomOut(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() / zoomSpeed());
    }

    CCPoint fingerMiddle() {
        auto first = m_fields->fingers.begin();
        auto second = std::next(first);
        return ccpMidpoint(first->second, second->second);
    }

    // A finger touches the screen
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) {
        bool used = EditorUI::ccTouchBegan(touch, event);
        if (used) {
            // ID 0 means no other finger was down, so forget old stuck fingers
            if (touch->getID() == 0) m_fields->fingers.clear();
            m_fields->fingers[touch->getID()] = touch->getLocation();
            if (m_fields->fingers.size() == 2) {
                m_fields->startDistance = this->fingerDistance();
                m_fields->startZoom = m_editorLayer->m_objectLayer->getScale();
                m_fields->startSpot = m_editorLayer->m_objectLayer->convertToNodeSpace(this->fingerMiddle());
            }
        }
        return used;
    }

    // A finger moves
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        auto found = m_fields->fingers.find(touch->getID());
        if (found != m_fields->fingers.end()) found->second = touch->getLocation();

        // Not 2 fingers: let the game do its normal thing
        if (m_fields->fingers.size() != 2 || m_fields->startDistance <= 0.f) {
            EditorUI::ccTouchMoved(touch, event);
            return;
        }

        // 2 fingers: only we move the level, so the game can't push it too
        auto level = m_editorLayer->m_objectLayer;
        float change = this->fingerDistance() / m_fields->startDistance;
        level->setScale(std::clamp(m_fields->startZoom * change, MIN_ZOOM, MAX_ZOOM));

        // Keep the same spot between your fingers
        auto spotNow = level->convertToWorldSpace(m_fields->startSpot);
        auto parent = level->getParent();
        CCPoint move = parent->convertToNodeSpace(this->fingerMiddle()) - parent->convertToNodeSpace(spotNow);
        level->setPosition(level->getPosition() + move);
        this->updateSlider();
        this->showZoom();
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
