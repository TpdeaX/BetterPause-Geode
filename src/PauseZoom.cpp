#include "PauseZoom.hpp"
#include "BetterPause.hpp"
#include "BetterPauseEnhancements.hpp"
#include "BetterInfoUtils.hpp"
#include <Geode/modify/CCScheduler.hpp>
#ifdef GEODE_IS_DESKTOP
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#endif
#include <algorithm>
#include <cmath>
#include <fmt/format.h>

#ifdef GEODE_IS_WINDOWS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using namespace geode::prelude;

PauseZoomManager* PauseZoomManager::s_instance = nullptr;

PauseZoomManager* PauseZoomManager::get() {
    if (!s_instance) {
        s_instance = new PauseZoomManager();
    }
    return s_instance;
}

void PauseZoomManager::onPause(PauseLayer* pauseLayer) {
    log::info("[BetterPause] PauseZoomManager::onPause pauseLayer={} enabled={}",
        static_cast<void*>(pauseLayer), Mod::get()->getSettingValue<bool>("enable-pause-zoom"));
    m_isPaused = true;
    m_isDragging = false;
    m_autoHiddenByZoom = false;
    m_zoom = 1.0f;
    m_pan = ccp(0.f, 0.f);
    m_pressedKeys.clear();
    m_lastMousePos = getMousePos();

    if (!Mod::get()->getSettingValue<bool>("enable-pause-zoom")) return;

#ifdef GEODE_IS_DESKTOP
    if (pauseLayer) {
        if (auto oldBadge = pauseLayer->getChildByID("pause-zoom-badge")) {
            oldBadge->removeFromParent();
        }
        m_badge = PauseZoomBadge::create();
        if (m_badge) {
            m_badge->setVisible(false);
            pauseLayer->addChild(m_badge, 9999);
        }
    }
#endif
}

void PauseZoomManager::onResume() {
    log::info("[BetterPause] PauseZoomManager::onResume wasPaused={} playLayer={}",
        m_isPaused, static_cast<void*>(PlayLayer::get()));
    m_isPaused = false;
    m_isDragging = false;
    m_autoHiddenByZoom = false;
    m_pressedKeys.clear();
    m_badge = nullptr;

    if (auto pl = PlayLayer::get()) {
        pl->setScale(1.0f);
        pl->setPosition(ccp(0.f, 0.f));
    }
    m_zoom = 1.0f;
    m_pan = ccp(0.f, 0.f);
}

void PauseZoomManager::resetZoom() {
    m_zoom = 1.0f;
    m_pan = ccp(0.f, 0.f);
    if (auto pl = PlayLayer::get()) {
        pl->setScale(1.0f);
        pl->setPosition(ccp(0.f, 0.f));
    }

    autoRestoreMenu();
    updateBadge();
}

void PauseZoomManager::autoHideMenu() {
    if (!m_isPaused) return;
    auto scene = CCScene::get();
    if (!scene) return;
    auto pauseLayer = scene->getChildByID("PauseLayer");
    if (!pauseLayer) return;
    auto bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("better-pause-node"));
    if (!bp) bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("simple-pause-node"));
    if (!bp) bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("classic-pause-node"));
    if (!bp) return;

    if (!bp->isHidden) {
        m_autoHiddenByZoom = true;
        bp->onHide(nullptr);
    }
}

void PauseZoomManager::autoRestoreMenu() {
    if (!m_isPaused) return;
    if (!m_autoHiddenByZoom) return;

    auto scene = CCScene::get();
    if (!scene) return;
    auto pauseLayer = scene->getChildByID("PauseLayer");
    if (!pauseLayer) return;
    auto bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("better-pause-node"));
    if (!bp) bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("simple-pause-node"));
    if (!bp) bp = typeinfo_cast<BetterPause*>(pauseLayer->getChildByID("classic-pause-node"));
    if (!bp) return;

    if (bp->isHidden) {
        bp->onHide(nullptr);
    }
    m_autoHiddenByZoom = false;
}

void PauseZoomManager::clampPan() {
    auto playLayer = PlayLayer::get();
    if (!playLayer) return;

    if (m_zoom <= 1.001f) {
        m_pan = ccp(0.f, 0.f);
        playLayer->setPosition(m_pan);
        return;
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    if (winSize.width <= 0.0f || winSize.height <= 0.0f) return;

    // Symmetrical PlayLayer clamping around screen center, with a slight margin in all directions
    float marginX = winSize.width * 0.12f;
    float marginY = winSize.height * 0.12f;
    float maxPanX = (winSize.width * 0.5f) * (m_zoom - 1.0f) + marginX;
    float maxPanY = (winSize.height * 0.5f) * (m_zoom - 1.0f) + marginY;

    m_pan.x = std::clamp(m_pan.x, -maxPanX, maxPanX);
    m_pan.y = std::clamp(m_pan.y, -maxPanY, maxPanY);

    playLayer->setPosition(m_pan);
}

void PauseZoomManager::zoom(float delta, CCPoint pivot) {
    auto playLayer = PlayLayer::get();
    if (!playLayer) return;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    float sensitivity = static_cast<float>(Mod::get()->getSettingValue<double>("pause-zoom-sensitivity"));
    // Smooth step (4% per tick instead of 15%)
    float zoomStep = 1.0f + (0.04f * sensitivity);
    float oldScale = playLayer->getScale();
    float newScale = oldScale;

    // Invert zoom direction as requested:
    // Scroll up (delta < 0 in Cocos CCMouseDispatcher) -> zoom in
    // Scroll down -> zoom out
    if (delta < 0) {
        newScale = oldScale * zoomStep;
    } else if (delta > 0) {
        newScale = oldScale / zoomStep;
    }

    // Minimum scale strictly 1.0f (no antizoom)
    newScale = std::clamp(newScale, 1.0f, 15.0f);
    if (newScale < 1.005f) {
        newScale = 1.0f;
    }

    if (std::abs(newScale - oldScale) < 0.0001f && newScale != 1.0f) return;

    CCPoint center = ccp(winSize.width * 0.5f, winSize.height * 0.5f);
    CCPoint newPos = {0.f, 0.f};
    if (newScale > 1.0f && oldScale > 0.0001f) {
        newPos = (pivot - center) * (1.0f - (newScale / oldScale)) + m_pan * (newScale / oldScale);
    }

    m_zoom = newScale;
    playLayer->setScale(newScale);
    m_pan = newPos;
    clampPan();

    if (m_zoom > 1.001f) {
        autoHideMenu();
    } else {
        autoRestoreMenu();
    }

    updateBadge();
}

void PauseZoomManager::pan(CCPoint delta) {
    if (m_zoom <= 1.001f) return;

    auto playLayer = PlayLayer::get();
    if (!playLayer) return;

    m_pan = m_pan + delta;
    clampPan();

    autoHideMenu();
    updateBadge();
}

bool PauseZoomManager::onScroll(float y, float x) {
    if (!m_isPaused) return false;
    if (!Mod::get()->getSettingValue<bool>("enable-pause-zoom")) return false;

    auto scene = CCScene::get();
    if (!scene) return false;

    auto pauseLayer = scene->getChildByID("PauseLayer");
    if (!pauseLayer) return false;

    if (pauseLayer->getChildByID("unpause-countdown-node")) {
        return false;
    }

    // Check if any popup or alert is active above PauseLayer
    for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (!child || child == pauseLayer) continue;
        if (child->isVisible()) {
            if (typeinfo_cast<FLAlertLayer*>(child) || typeinfo_cast<CCBlockLayer*>(child)) {
                return false; // Modals/popups are open, block background zoom!
            }
        }
    }

    // Check if mouse is hovering over BetterPause's button list
    auto betterPause = static_cast<BetterPause*>(pauseLayer->getChildByID("better-pause-node"));
    if (!betterPause) betterPause = static_cast<BetterPause*>(pauseLayer->getChildByID("simple-pause-node"));
    if (!betterPause) betterPause = static_cast<BetterPause*>(pauseLayer->getChildByID("classic-pause-node"));
    if (betterPause) {
        if (betterPause->buttonsList && BetterInfo::isHoveringNode(betterPause->buttonsList)) {
            return false; // let buttonsList scroll
        }
        if (betterPause->layerMenuScrollButtons && BetterInfo::isHoveringNode(betterPause->layerMenuScrollButtons)) {
            return false; // let layerMenuScrollButtons scroll
        }
    }

    CCPoint mousePos = getMousePos();
    zoom(y, mousePos);
    return true;
}

void PauseZoomManager::onKey(cocos2d::enumKeyCodes key, bool down) {
    if (auto scene = CCScene::get()) {
        if (auto pauseLayer = scene->getChildByID("PauseLayer")) {
            if (pauseLayer->getChildByID("unpause-countdown-node")) {
                m_pressedKeys.clear();
                return;
            }
        }
    }

    if (down) {
        m_pressedKeys.insert(static_cast<int>(key));
        if (key == cocos2d::enumKeyCodes::KEY_R || key == 'r' || key == 'R') {
            resetZoom();
        }
    } else {
        m_pressedKeys.erase(static_cast<int>(key));
    }
}

void PauseZoomManager::update(float dt) {
    if (!m_isPaused) return;

    auto playLayer = PlayLayer::get();
    if (!playLayer) return;

    auto pauseLayer = CCScene::get()->getChildByID("PauseLayer");
    if (!pauseLayer) {
        onResume();
        return;
    }

    if (pauseLayer->getChildByID("unpause-countdown-node")) {
        m_pressedKeys.clear();
        return;
    }

    if (!Mod::get()->getSettingValue<bool>("enable-pause-zoom")) return;

#ifdef GEODE_IS_DESKTOP
    // Pan speed
    float panSpeedSetting = static_cast<float>(Mod::get()->getSettingValue<double>("pause-zoom-pan-speed"));
    float speed = 350.0f * panSpeedSetting;

    // Shift speed multiplier
    bool shiftPressed = false;
    auto kb = CCKeyboardDispatcher::get();
    if (kb && kb->getShiftKeyPressed()) {
        shiftPressed = true;
    }
    if (m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_Shift)) ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_LeftShift)) ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_RightShift))) {
        shiftPressed = true;
    }
    if (shiftPressed) {
        speed *= 2.5f;
    }

    CCPoint moveDelta = {0.f, 0.f};

    // W / Up: move PlayLayer down so camera views upwards
    if (m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_W)) ||
        m_pressedKeys.count('W') || m_pressedKeys.count('w') ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_Up))) {
        moveDelta.y -= speed * dt;
    }
    // S / Down: move PlayLayer up so camera views downwards
    if (m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_S)) ||
        m_pressedKeys.count('S') || m_pressedKeys.count('s') ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_Down))) {
        moveDelta.y += speed * dt;
    }
    // A / Left: move PlayLayer right so camera views leftwards
    if (m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_A)) ||
        m_pressedKeys.count('A') || m_pressedKeys.count('a') ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_Left))) {
        moveDelta.x += speed * dt;
    }
    // D / Right: move PlayLayer left so camera views rightwards
    if (m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_D)) ||
        m_pressedKeys.count('D') || m_pressedKeys.count('d') ||
        m_pressedKeys.count(static_cast<int>(cocos2d::enumKeyCodes::KEY_Right))) {
        moveDelta.x -= speed * dt;
    }

    if (moveDelta.x != 0.f || moveDelta.y != 0.f) {
        pan(moveDelta);
    }

    // Mouse drag handling
    CCPoint currentMouse = getMousePos();
#ifdef GEODE_IS_WINDOWS
    bool isMousePanning = ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0) ||
                          ((GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0);
    if (isMousePanning) {
        if (m_isDragging) {
            CCPoint mouseDelta = currentMouse - m_lastMousePos;
            pan(mouseDelta);
        }
        m_isDragging = true;
    } else {
        m_isDragging = false;
    }
#endif
    m_lastMousePos = currentMouse;
#endif // GEODE_IS_DESKTOP
}

void PauseZoomManager::updateBadge() {
    if (m_badge) {
        bool showZoomUI = (m_zoom > 1.001f);
        m_badge->setVisible(showZoomUI);
        if (showZoomUI) {
            m_badge->updateBadge(m_zoom, m_pan);
        }
    }
}

PauseZoomBadge* PauseZoomBadge::create() {
    auto ret = new PauseZoomBadge();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool PauseZoomBadge::init() {
    if (!CCNode::init()) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    auto bg = CCScale9Sprite::create("square02_small.png");
    bg->setContentSize({ 90.f, 26.f });
    bg->setColor({ 0, 0, 0 });
    bg->setOpacity(160);

    m_label = CCLabelBMFont::create("Zoom: x1.00", "bigFont.fnt");
    m_label->setScale(0.35f);
    m_label->setPosition({ 45.f, 13.f });
    bg->addChild(m_label);

    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    menu->setTouchPriority(-500);

    m_button = CCMenuItemSpriteExtra::create(
        bg,
        this,
        menu_selector(PauseZoomBadge::onReset)
    );
    m_button->setPosition({ 0.f, 0.f });
    menu->addChild(m_button);
    this->addChild(menu);

    // Create minimap / radar box
    m_minimap = CCDrawNode::create();
    const float MW = 76.0f;
    const float MH = 42.0f;
    m_minimap->setPosition({ -MW / 2.0f, -13.0f - 4.0f - MH });
    this->addChild(m_minimap);

    this->setPosition({ winSize.width - 55.f, winSize.height - 18.f });
    this->setID("pause-zoom-badge");

    return true;
}

void PauseZoomBadge::updateBadge(float zoom, CCPoint pan) {
    if (m_label) {
        m_label->setString(fmt::format("Zoom: x{:.2f}", zoom).c_str());
        if (std::abs(zoom - 1.0f) > 0.01f || pan.getLength() > 1.0f) {
            m_label->setColor({ 255, 230, 100 });
        } else {
            m_label->setColor({ 255, 255, 255 });
        }
    }

    if (!m_minimap) return;

    m_minimap->clear();

    const float MW = 76.0f;
    const float MH = 42.0f;

    bool usePlayerTheme = Mod::get()->getSettingValue<bool>("enable-player-theme");
    auto borderCol = usePlayerTheme ? BetterPauseTheme::getPlayerCol1F(0.85f) : ccc4f(0.80f, 0.80f, 0.85f, 0.50f);

    // Outer radar frame: sleek thin border + highly transparent glass background so game shines through
    CCPoint outerPts[4] = {
        ccp(0.0f, 0.0f),
        ccp(MW, 0.0f),
        ccp(MW, MH),
        ccp(0.0f, MH)
    };
    m_minimap->drawPolygon(
        outerPts,
        4,
        ccc4f(0.02f, 0.02f, 0.04f, 0.28f),
        1.0f,
        borderCol
    );

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    if (winSize.width <= 0.0f || winSize.height <= 0.0f || zoom <= 0.0f) return;

    // Viewport calculation within PlayLayer (centered anchor)
    float normX = 0.5f - (0.5f + pan.x / winSize.width) / zoom;
    float normY = 0.5f - (0.5f + pan.y / winSize.height) / zoom;
    float normW = 1.0f / zoom;
    float normH = 1.0f / zoom;

    float boxW = std::clamp(normW * MW, 3.0f, MW);
    float boxH = std::clamp(normH * MH, 3.0f, MH);

    float x1 = std::clamp(normX * MW, 0.0f, std::max(0.0f, MW - boxW));
    float x2 = std::min(MW, x1 + boxW);
    float y1 = std::clamp(normY * MH, 0.0f, std::max(0.0f, MH - boxH));
    float y2 = std::min(MH, y1 + boxH);

    CCPoint innerPts[4] = {
        ccp(x1, y1),
        ccp(x2, y1),
        ccp(x2, y2),
        ccp(x1, y2)
    };

    // Inner viewport indicator: softer transparent dark red fill + sleek crimson border
    m_minimap->drawPolygon(
        innerPts,
        4,
        ccc4f(0.65f, 0.06f, 0.06f, 0.08f),
        1.0f,
        ccc4f(0.75f, 0.10f, 0.10f, 0.85f)
    );
}

void PauseZoomBadge::updateZoom(float zoom) {
    updateBadge(zoom, PauseZoomManager::get()->getPan());
}

void PauseZoomBadge::onReset(CCObject* sender) {
    PauseZoomManager::get()->resetZoom();
}

// Global Hooks for input dispatching
#ifdef GEODE_IS_DESKTOP
class $modify(PauseZoomMouse, cocos2d::CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        if (PauseZoomManager::get()->isPaused()) {
            if (PauseZoomManager::get()->onScroll(y, x)) {
                return true;
            }
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(PauseZoomKeyboard, cocos2d::CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(cocos2d::enumKeyCodes key, bool isKeyDown, bool isKeyRepeat, double timestamp) {
        if (PauseZoomManager::get()->isPaused()) {
            PauseZoomManager::get()->onKey(key, isKeyDown);
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat, timestamp);
    }
};
#endif // GEODE_IS_DESKTOP

class $modify(PauseZoomScheduler, cocos2d::CCScheduler) {
    void update(float dt) {
        UnpauseCountdownNode::updateActiveCountdown(dt);
        PauseZoomManager::get()->update(dt);
        CCScheduler::update(dt);
    }
};
