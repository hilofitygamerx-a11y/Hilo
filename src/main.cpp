#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <cmath>

using namespace geode::prelude;

class HiloOverlay final : public CCLayer {
    CCDrawNode* m_bubble = nullptr;
    CCLabelBMFont* m_title = nullptr;
    CCLabelBMFont* m_info = nullptr;
    CCMenu* m_closeMenu = nullptr;

    CCPoint m_returnPosition = CCPointZero;
    CCPoint m_touchOffset = CCPointZero;
    CCPoint m_touchStart = CCPointZero;
    CCPoint m_animFrom = CCPointZero;
    CCPoint m_animTo = CCPointZero;

    bool m_dragging = false;
    bool m_gameplayMode = false;
    bool m_open = false;
    bool m_animating = false;
    bool m_opening = false;
    float m_animTime = 0.f;
    float m_animStart = 0.f;
    float m_animEnd = 0.f;

    static constexpr float BUBBLE_SIZE = 32.f;
    static constexpr float ANIM_DURATION = 0.27f;
    float m_panelWidth = 320.f;
    float m_panelHeight = 210.f;

    void drawRoundedShape(float width, float height, float radius) {
        CCPoint outer[64];
        CCPoint inner[64];
        unsigned int count = 0;
        float halfW = width * 0.5f;
        float halfH = height * 0.5f;
        float r = MIN(radius, MIN(halfW, halfH));

        const CCPoint centers[4] = {
            ccp(halfW - r, halfH - r),
            ccp(-halfW + r, halfH - r),
            ccp(-halfW + r, -halfH + r),
            ccp(halfW - r, -halfH + r)
        };

        for (int corner = 0; corner < 4; ++corner) {
            float start = corner * 90.f;
            for (int step = 0; step < 16; ++step) {
                float angle = (start + step * 5.625f) * 0.01745329252f;
                outer[count] = ccp(
                    centers[corner].x + std::cos(angle) * r,
                    centers[corner].y + std::sin(angle) * r
                );
                ++count;
            }
        }

        m_bubble->clear();
        m_bubble->drawPolygon(outer, count, ccc4f(1.f, 1.f, 1.f, 1.f), 0.f, ccc4f(1.f, 1.f, 1.f, 1.f));

        unsigned int innerCount = 0;
        float iw = MAX(2.f, width - 4.f);
        float ih = MAX(2.f, height - 4.f);
        float ir = MAX(1.f, r - 2.f);
        float iHalfW = iw * 0.5f;
        float iHalfH = ih * 0.5f;
        const CCPoint innerCenters[4] = {
            ccp(iHalfW - ir, iHalfH - ir),
            ccp(-iHalfW + ir, iHalfH - ir),
            ccp(-iHalfW + ir, -iHalfH + ir),
            ccp(iHalfW - ir, -iHalfH + ir)
        };
        for (int corner = 0; corner < 4; ++corner) {
            float start = corner * 90.f;
            for (int step = 0; step < 16; ++step) {
                float angle = (start + step * 5.625f) * 0.01745329252f;
                inner[innerCount] = ccp(
                    innerCenters[corner].x + std::cos(angle) * ir,
                    innerCenters[corner].y + std::sin(angle) * ir
                );
                ++innerCount;
            }
        }
        m_bubble->drawPolygon(inner, innerCount, ccc4f(0.035f, 0.035f, 0.045f, 0.99f), 0.f, ccc4f(0.035f, 0.035f, 0.045f, 0.99f));
    }

    void updateShape(float amount) {
        float width = BUBBLE_SIZE + (m_panelWidth - BUBBLE_SIZE) * amount;
        float height = BUBBLE_SIZE + (m_panelHeight - BUBBLE_SIZE) * amount;
        float radius = 19.f + (14.f - 19.f) * amount;
        drawRoundedShape(width, height, radius);
    }

    void startMorph(bool opening) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        CCPoint center = ccp(win.width * 0.5f, win.height * 0.5f);

        m_opening = opening;
        m_animating = true;
        m_animTime = 0.f;
        m_animStart = opening ? 0.f : 1.f;
        m_animEnd = opening ? 1.f : 0.f;
        m_animFrom = opening ? m_returnPosition : center;
        m_animTo = opening ? center : m_returnPosition;

        if (opening) {
            m_open = true;
            m_title->setVisible(false);
            m_info->setVisible(false);
            m_closeMenu->setVisible(false);
        } else {
            m_title->setVisible(false);
            m_info->setVisible(false);
            m_closeMenu->setVisible(false);
        }

        scheduleUpdate();
    }

public:
    static HiloOverlay* create() {
        auto ret = new HiloOverlay();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();
        m_panelWidth = MAX(180.f, win.width - 28.f);
        m_panelHeight = MAX(180.f, win.height - 28.f);
        m_returnPosition = ccp(win.width - 25.f, win.height * 0.55f);

        m_bubble = CCDrawNode::create();
        if (!m_bubble) return false;
        m_bubble->setPosition(m_returnPosition);
        addChild(m_bubble, 10);
        updateShape(0.f);

        m_title = CCLabelBMFont::create("Hilo", "bigFont.fnt");
        m_info = CCLabelBMFont::create("First version", "bigFont.fnt");
        if (m_title) {
            m_title->setScale(0.65f);
            m_title->setPosition(ccp(0.f, m_panelHeight * 0.5f - 31.f));
            m_title->setVisible(false);
            m_bubble->addChild(m_title, 2);
        }
        if (m_info) {
            m_info->setScale(0.38f);
            m_info->setOpacity(170);
            m_info->setPosition(CCPointZero);
            m_info->setVisible(false);
            m_bubble->addChild(m_info, 2);
        }

        auto closeLabel = CCLabelBMFont::create("X", "bigFont.fnt");
        m_closeMenu = CCMenu::create();
        if (closeLabel && m_closeMenu) {
            auto closeItem = CCMenuItemLabel::create(closeLabel, this, menu_selector(HiloOverlay::onClose));
            if (closeItem) {
                closeItem->setPosition(ccp(m_panelWidth * 0.5f - 23.f, m_panelHeight * 0.5f - 22.f));
                m_closeMenu->setPosition(CCPointZero);
                m_closeMenu->addChild(closeItem);
                m_closeMenu->setVisible(false);
                m_bubble->addChild(m_closeMenu, 3);
            }
        }

        setTouchMode(kCCTouchesOneByOne);
        setTouchPriority(-500);
        setTouchEnabled(true);
        return true;
    }

    void update(float dt) override {
        if (!m_animating) return;
        m_animTime += dt;
        float t = MIN(1.f, m_animTime / ANIM_DURATION);
        float eased = t * t * (3.f - 2.f * t);
        float amount = m_animStart + (m_animEnd - m_animStart) * eased;

        m_bubble->setPosition(ccp(
            m_animFrom.x + (m_animTo.x - m_animFrom.x) * eased,
            m_animFrom.y + (m_animTo.y - m_animFrom.y) * eased
        ));
        updateShape(amount);

        if (t >= 1.f) {
            unscheduleUpdate();
            m_animating = false;
            if (m_opening) {
                m_title->setVisible(true);
                m_info->setVisible(true);
                m_closeMenu->setVisible(true);
            } else {
                m_open = false;
                m_bubble->setPosition(m_returnPosition);
                updateShape(0.f);
            }
        }
    }

    void setGameplayMode(bool inGameplay) {
        m_gameplayMode = inGameplay;
        m_dragging = false;
        setVisible(!inGameplay);
        setTouchEnabled(!inGameplay);
    }

    void onClose(CCObject*) {
        if (m_gameplayMode || !m_open || m_animating) return;
        startMorph(false);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (m_gameplayMode || m_open || m_animating || !m_bubble) return false;
        auto point = convertToNodeSpace(touch->getLocation());
        if (ccpDistance(point, m_bubble->getPosition()) > 22.f) return false;
        m_dragging = true;
        m_touchStart = point;
        m_touchOffset = ccpSub(m_bubble->getPosition(), point);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (m_gameplayMode || !m_dragging || m_open) return;
        auto point = convertToNodeSpace(touch->getLocation());
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto next = ccpAdd(point, m_touchOffset);
        next.x = MAX(19.f, MIN(win.width - 19.f, next.x));
        next.y = MAX(19.f, MIN(win.height - 19.f, next.y));
        m_bubble->setPosition(next);
        m_returnPosition = next;
    }

    void ccTouchEnded(CCTouch* touch, CCEvent*) override {
        if (m_gameplayMode || !m_dragging) return;
        m_dragging = false;
        auto point = convertToNodeSpace(touch->getLocation());
        if (ccpDistance(point, m_touchStart) < 9.f) startMorph(true);
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_dragging = false;
    }
};

static HiloOverlay* g_hiloOverlay = nullptr;

class $modify(HiloPlayLayer, PlayLayer) {
    void onEnter() {
        PlayLayer::onEnter();
        // Hide during active gameplay and when resuming.
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(true);
    }

    void startGame() {
        PlayLayer::startGame();
        // Hide as soon as the level actually starts.
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(true);
    }

    void pauseGame(bool unfocused) {
        PlayLayer::pauseGame(unfocused);
        // Keep the overlay hidden during editor playtests, including their pause menu.
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(m_isTestMode);
    }

    void resume() {
        PlayLayer::resume();
        // Hide the overlay as soon as gameplay resumes.
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(true);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        // Restarting from the pause menu must keep the overlay hidden.
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(true);
    }

    void onQuit() {
        PlayLayer::onQuit();
        if (g_hiloOverlay) g_hiloOverlay->setGameplayMode(false);
    }
};

$on_mod(Loaded) {
    if (auto manager = geode::OverlayManager::get()) {
        g_hiloOverlay = HiloOverlay::create();
        if (g_hiloOverlay) {
            manager->addChild(g_hiloOverlay, 10000);
            g_hiloOverlay->setVisible(true);
            log::info("Hilo v0.2.2 loaded with persistent overlay");
        } else {
            log::error("HiloOverlay creation failed");
        }
    } else {
        log::error("OverlayManager unavailable");
    }
}
