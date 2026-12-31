#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace geode::prelude;

namespace {

bool isModEnabled() {
    return Mod::get()->getSettingValue<bool>("enabled");
}

bool hasVisibleModalOverlay(CCScene* scene, CCNode* ignoreNode = nullptr) {
    if (!scene) return true;
    for (auto* child : CCArrayExt<CCNode*>(scene->getChildren())) {
        if (!child || child == ignoreNode || !child->isVisible()) continue;
        if (typeinfo_cast<FLAlertLayer*>(child)) {
            return true;
        }
    }
    return false;
}

bool isTopSceneFor(CCNode* node) {
    auto* scene = CCScene::get();
    return node && scene && node->getParent() == scene;
}

GLubyte getConfiguredOpacity() {
    auto val = Mod::get()->getSettingValue<int64_t>("ui-opacity");
    return static_cast<GLubyte>(std::clamp<int64_t>(val, 10, 255));
}

float getConfiguredScale() {
    auto val = Mod::get()->getSettingValue<double>("ui-scale");
    return static_cast<float>(std::clamp<double>(val, 0.3, 1.5));
}

float getConfiguredYOffset() {
    auto val = Mod::get()->getSettingValue<int64_t>("ui-y-offset");
    return static_cast<float>(std::clamp<int64_t>(val, 10, 300));
}

template <class T>
void applyFadeState(T* node, GLubyte baseOpacity, bool autoFade, bool pulse) {
    if (!node) return;
    node->stopAllActions();
    GLubyte dimmed = static_cast<GLubyte>(std::min<int>(baseOpacity, 45));
    if (!autoFade) {
        node->setOpacity(baseOpacity);
        return;
    }

    if (pulse) {
        node->setOpacity(baseOpacity);
        node->runAction(CCSequence::create(
            CCDelayTime::create(1.2f),
            CCFadeTo::create(0.4f, dimmed),
            nullptr
        ));
    } else {
        node->setOpacity(dimmed);
    }
}

} // namespace

class $modify(StartPosPlayLayer, PlayLayer) {
    struct Fields {
        std::vector<StartPosObject*> startPositions;
        int currentIndex = 0; // 0 = 0% start, 1..N = startPositions[index - 1]
        CCNode* hudContainer = nullptr;
        CCLabelBMFont* hudLabel = nullptr;
        CCSprite* leftArrowSprite = nullptr;
        CCSprite* rightArrowSprite = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "previous-startpos"),
            [this](Keybind const&, bool down, bool repeat, double) {
                if (!down || repeat) return ListenerResult::Propagate;
                if (this->switchStartPos(-1)) {
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "next-startpos"),
            [this](Keybind const&, bool down, bool repeat, double) {
                if (!down || repeat) return ListenerResult::Propagate;
                if (this->switchStartPos(1)) {
                    return ListenerResult::Stop;
                }
                return ListenerResult::Propagate;
            }
        );

        return true;
    }

    void addObject(GameObject* obj) {
        PlayLayer::addObject(obj);

        if (auto* sp = typeinfo_cast<StartPosObject*>(obj)) {
            m_fields->startPositions.push_back(sp);
        }
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        auto& list = m_fields->startPositions;
        if (list.empty()) {
            return;
        }

        std::sort(list.begin(), list.end(), [](StartPosObject* a, StartPosObject* b) {
            if (a->getPositionX() != b->getPositionX()) {
                return a->getPositionX() < b->getPositionX();
            }
            return a->getPositionY() < b->getPositionY();
        });

        m_fields->currentIndex = 0;
        if (this->m_startPosObject) {
            for (std::size_t i = 0; i < list.size(); ++i) {
                if (list[i] == this->m_startPosObject) {
                    m_fields->currentIndex = static_cast<int>(i) + 1;
                    break;
                }
            }
        }

        this->createStartPosHud();
        this->updateHudVisuals(true);
    }

    void createStartPosHud() {
        if (!this->m_uiLayer || m_fields->hudContainer) {
            return;
        }

        auto winSize = CCDirector::get()->getWinSize();

        auto* container = CCNode::create();
        container->setID("startpos-switcher-hud"_spr);
        container->setPosition({winSize.width / 2.f, getConfiguredYOffset()});
        container->setScale(getConfiguredScale());
        container->setZOrder(100);
        this->m_uiLayer->addChild(container);
        m_fields->hudContainer = container;

        auto* label = CCLabelBMFont::create("0/0", "bigFont.fnt");
        label->setID("startpos-label"_spr);
        label->setScale(0.6f);
        label->setPosition({0.f, 0.f});
        container->addChild(label);
        m_fields->hudLabel = label;

        if (Mod::get()->getSettingValue<bool>("show-buttons")) {
            auto* menu = CCMenu::create();
            menu->setID("startpos-arrows-menu"_spr);
            menu->setPosition({0.f, 0.f});
            container->addChild(menu);

            auto* leftSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            leftSprite->setScale(0.55f);
            m_fields->leftArrowSprite = leftSprite;

            auto* leftBtn = CCMenuItemSpriteExtra::create(
                leftSprite,
                this,
                menu_selector(StartPosPlayLayer::onPrevStartPos)
            );
            leftBtn->setID("prev-startpos-btn"_spr);
            leftBtn->setPosition({-68.f, 0.f});
            menu->addChild(leftBtn);

            auto* rightSprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            rightSprite->setScale(0.55f);
            rightSprite->setFlipX(true);
            m_fields->rightArrowSprite = rightSprite;

            auto* rightBtn = CCMenuItemSpriteExtra::create(
                rightSprite,
                this,
                menu_selector(StartPosPlayLayer::onNextStartPos)
            );
            rightBtn->setID("next-startpos-btn"_spr);
            rightBtn->setPosition({68.f, 0.f});
            menu->addChild(rightBtn);
        }
    }

    void updateHudVisuals(bool pulse) {
        if (!m_fields->hudContainer || !m_fields->hudLabel) {
            return;
        }

        bool visible = isModEnabled() && Mod::get()->getSettingValue<bool>("show-ui");
        m_fields->hudContainer->setVisible(visible);
        if (!visible) {
            return;
        }

        auto winSize = CCDirector::get()->getWinSize();
        m_fields->hudContainer->setPosition({winSize.width / 2.f, getConfiguredYOffset()});
        m_fields->hudContainer->setScale(getConfiguredScale());

        auto text = fmt::format("{}/{}", m_fields->currentIndex, m_fields->startPositions.size());
        m_fields->hudLabel->setString(text.c_str());

        auto baseOpacity = getConfiguredOpacity();
        bool autoFade = Mod::get()->getSettingValue<bool>("auto-fade");
        applyFadeState(m_fields->hudLabel, baseOpacity, autoFade, pulse);
        applyFadeState(m_fields->leftArrowSprite, baseOpacity, autoFade, pulse);
        applyFadeState(m_fields->rightArrowSprite, baseOpacity, autoFade, pulse);
    }

    bool canSwitchNow() {
        if (!isModEnabled()) return false;
        if (m_fields->startPositions.empty()) return false;
        if (!isTopSceneFor(this)) return false;
        if (this->m_isPaused || this->m_hasCompletedLevel) return false;
        return !hasVisibleModalOverlay(CCScene::get());
    }

    bool switchStartPos(int delta) {
        if (!this->canSwitchNow()) {
            return false;
        }

        int count = static_cast<int>(m_fields->startPositions.size());
        bool includeZero = Mod::get()->getSettingValue<bool>("include-zero-percent");
        bool wrapAround = Mod::get()->getSettingValue<bool>("wrap-around");

        int minIndex = includeZero ? 0 : 1;
        int maxIndex = count;
        int nextIndex = m_fields->currentIndex + delta;

        if (nextIndex < minIndex) {
            nextIndex = wrapAround ? maxIndex : minIndex;
        } else if (nextIndex > maxIndex) {
            nextIndex = wrapAround ? minIndex : maxIndex;
        }

        if (nextIndex == m_fields->currentIndex) {
            this->updateHudVisuals(true);
            return true;
        }

        m_fields->currentIndex = nextIndex;
        StartPosObject* target = (nextIndex > 0)
            ? m_fields->startPositions[static_cast<std::size_t>(nextIndex - 1)]
            : nullptr;

        if (this->m_isPracticeMode && Mod::get()->getSettingValue<bool>("clear-checkpoints-on-switch")) {
            this->removeAllCheckpoints();
        }

        this->setActiveStartPosObject(target);
        this->resetLevelFromStart();
        this->updateVisibility(0.f);
        this->updateCamera(0.f);
        this->updateTestModeLabel();

        if (Mod::get()->getSettingValue<bool>("restart-music")) {
            this->startMusic();
        }

        this->updateHudVisuals(true);
        return true;
    }

    void onPrevStartPos(CCObject*) {
        this->switchStartPos(-1);
    }

    void onNextStartPos(CCObject*) {
        this->switchStartPos(1);
    }
};
