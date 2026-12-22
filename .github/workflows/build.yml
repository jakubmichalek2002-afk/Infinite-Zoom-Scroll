#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>

using namespace geode::prelude;

// Safety bounds only: a scale of 0 or infinity would break the editor.
constexpr float MIN_ZOOM = 0.001f;
constexpr float MAX_ZOOM = 1000.f;
constexpr float STEP = 1.1f; // multiply, so each step feels the same at any zoom

class $modify(InfiniteZoomUI, EditorUI) {
    // Replaces the game's version, which clamps the zoom
    void updateZoom(float zoom) {
        auto layer = m_editorLayer->m_objectLayer;
        auto parent = layer->getParent();
        auto size = CCDirector::get()->getWinSize();
        CCPoint center { size.width / 2, size.height / 2 };

        // Keep the point in the middle of the screen where it is
        auto anchor = layer->convertToNodeSpace(center);
        layer->setScale(std::clamp(zoom, MIN_ZOOM, MAX_ZOOM));
        auto moved = layer->convertToWorldSpace(anchor);

        layer->setPosition(layer->getPosition()
            + parent->convertToNodeSpace(center)
            - parent->convertToNodeSpace(moved));

        this->updateSlider();
    }

    void zoomIn(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() * STEP);
    }

    void zoomOut(CCObject*) {
        this->updateZoom(m_editorLayer->m_objectLayer->getScale() / STEP);
    }
};
