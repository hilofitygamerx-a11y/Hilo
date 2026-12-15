#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class HiloOverlay final : public CCLayer {
    CCDrawNode* m_bubble = nullptr;
    CCLayerColor* m_window = nullptr;
    CCPoint m_returnPosition = CCPointZero;
    CCPoint m_touchOffset = CCPointZero;
    CCPoint m_touchStart = CCPointZero;
    bool m_dragging = false;
    bool m_open = false;
    bool m_animating = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_returnPosition = ccp(win.width - 38.f, win.height * 0.55f);

        m_bubble = CCDrawNode::create();
        if (!m_bubble) return false;
        m_bubble->drawDot(CCPointZero, 22.f, ccc4f(1.f, 1.f, 1.f, 1.f));
        m_bubble->drawDot(CCPointZero, 18.f, ccc4f(0.035f, 0.035f, 0.045f, 1.f));
        m_bubble->setPosition(m_returnPosition);
        addChild(m_bubble, 10);

        setTouchMode(kCCTouchesOneByOne);
        setTouchPriority(-500);
        setTouchEnabled(true);
        return true;
    }

    void showWindow() {
        if (m_open) return;
        m_open = true;
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto size = CCSizeMake(270.f, 175.f);
        m_window = CCLayerColor::create(ccc4(19, 19, 25, 248), size.width, size.height);
        if (!m_window) {
            m_open = false;
            m_bubble->setScale(1.f);
            m_bubble->setPosition(m_returnPosition);
            return;
        }

        m_window->setAnchorPoint(ccp(0.5f, 0.5f));
        m_window->setPosition(ccp(win.width / 2.f, win.height / 2.f));
        m_window->setScale(0.05f);
        addChild(m_window, 20);

        auto title = CCLabelBMFont::create("Hilo", "bigFont.fnt");
        if (title) {
            title->setScale(0.65f);
            title->setPosition(ccp(size.width / 2.f, size.height - 32.f));
            m_window->addChild(title);
        }
        auto info = CCLabelBMFont::create("First version", "bigFont.fnt");
        if (info) {
            info->setScale(0.38f);
            info->setOpacity(170);
            info->setPosition(ccp(size.width / 2.f, size.height / 2.f));
            m_window->addChild(info);
        }

        auto closeLabel = CCLabelBMFont::create("X", "bigFont.fnt");
        auto menu = CCMenu::create();
        if (closeLabel && menu) {
            auto closeItem = CCMenuItemLabel::create(closeLabel, this, menu_selector(HiloOverlay::onClose));
            if (closeItem) {
                closeItem->setPosition(ccp(size.width - 22.f, size.height - 22.f));
                menu->setPosition(CCPointZero);
                menu->addChild(closeItem);
                m_window->addChild(menu, 5);
            }
        }
        m_window->runAction(CCSequence::create(
            CCEaseBackOut::create(CCScaleTo::create(0.28f, 1.f)),
            CCCallFunc::create(this, callfunc_selector(HiloOverlay::finishOpenAnimation)),
            nullptr
        ));
    }

    void finishOpenAnimation() { m_animating = false; }

    void onClose(CCObject*) {
        if (!m_open || !m_window || m_animating) return;
        m_animating = true;
        m_window->runAction(CCSequence::create(
            CCEaseSineInOut::create(CCScaleTo::create(0.20f, 0.05f)),
            CCCallFunc::create(this, callfunc_selector(HiloOverlay::finishClose)),
            nullptr
        ));
    }

    void finishClose() {
        m_open = false;
        m_animating = true;
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_bubble->setPosition(ccp(win.width / 2.f, win.height / 2.f));
        m_bubble->setScale(0.05f);
        m_bubble->runAction(CCSpawn::create(
            CCEaseSineInOut::create(CCMoveTo::create(0.28f, m_returnPosition)),
            CCEaseSineInOut::create(CCScaleTo::create(0.28f, 1.f)),
            CCCallFunc::create(this, callfunc_selector(HiloOverlay::finishReturnAnimation)),
            nullptr
        ));
    }

    void finishReturnAnimation() { m_animating = false; }

    void openFromBubble() {
        if (m_open || m_animating) return;
        m_animating = true;
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_bubble->stopAllActions();
        m_bubble->runAction(CCSequence::create(
            CCEaseSineInOut::create(CCMoveTo::create(0.28f, ccp(win.width / 2.f, win.height / 2.f))),
            CCCallFunc::create(this, callfunc_selector(HiloOverlay::showWindow)),
            nullptr
        ));
        m_bubble->runAction(CCEaseSineInOut::create(CCScaleTo::create(0.28f, 0.15f)));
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

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (m_open || m_animating || !m_bubble) return false;
        auto point = convertToNodeSpace(touch->getLocation());
        if (ccpDistance(point, m_bubble->getPosition()) > 28.f) return false;
        m_dragging = true;
        m_touchStart = point;
        m_touchOffset = ccpSub(m_bubble->getPosition(), point);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragging || m_open) return;
        auto point = convertToNodeSpace(touch->getLocation());
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto next = ccpAdd(point, m_touchOffset);
        next.x = MAX(22.f, MIN(win.width - 22.f, next.x));
        next.y = MAX(22.f, MIN(win.height - 22.f, next.y));
        m_bubble->setPosition(next);
        m_returnPosition = next;
    }

    void ccTouchEnded(CCTouch* touch, CCEvent*) override {
        if (!m_dragging) return;
        m_dragging = false;
        auto point = convertToNodeSpace(touch->getLocation());
        if (ccpDistance(point, m_touchStart) < 9.f) openFromBubble();
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override { m_dragging = false; }
};

class $modify(HiloMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto overlay = HiloOverlay::create()) addChild(overlay, 10000);
        return true;
    }
};

$on_mod(Loaded) {
    log::info("Hilo v0.1.0 loaded");
}
