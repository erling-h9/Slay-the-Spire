#include "app/SettingsLayer.h"

#include "audio/include/AudioEngine.h"
#include "ui/Theme.h"
#include "ui/UiButton.h"
#include <algorithm>

USING_NS_CC;

namespace {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
GLViewImpl* view() {
    return static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
}
#endif
}  // namespace

void SettingsLayer::open() {
    auto scene = Director::getInstance()->getRunningScene();
    if (scene && !scene->getChildByName("settings")) {
        auto panel = SettingsLayer::create();
        panel->setName("settings");
        scene->addChild(panel, 200);
    }
}

void SettingsLayer::playClick() {
    experimental::AudioEngine::play2d("audio/click.wav", false, 0.5f);
}

void SettingsLayer::updateLabels() {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    mode_->setString(view()->isFullscreen() ? "全屏" : "窗口");
#else
    mode_->setString("系统默认");
#endif
}

bool SettingsLayer::init() {
    if (!LayerColor::initWithColor(Color4B(4, 6, 11, 186))) return false;
    auto modal = EventListenerTouchOneByOne::create();
    modal->setSwallowTouches(true);
    modal->onTouchBegan = [](Touch*, Event*) { return true; };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(modal, this);
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyReleased = [this](EventKeyboard::KeyCode code, Event* event) {
        event->stopPropagation();
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE) removeFromParent();
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);

    auto panel = Theme::panel(Size(526, 300), 18, Theme::BG_BOTTOM, Theme::GOLD, 1.5f);
    panel->setPosition(Vec2(640, 360));
    addChild(panel);
    auto label = [this](const std::string& text, float x, float y, int size, Color4F color) {
        auto l = Theme::label(text, static_cast<float>(size), color);
        l->setPosition(Vec2(x, y));
        addChild(l, 1);
        return l;
    };
    auto button = [this](const std::string& text, float x, float y, float width,
                         const std::function<void()>& action, bool primary = false) {
        auto b = UiButton::create(text, Size(width, 44),
            primary ? UiButton::Style::Primary : UiButton::Style::Ghost, action);
        b->setPosition(Vec2(x, y));
        addChild(b, 2);
        return b;
    };
    label("游戏设置", 640, 463, 28, Theme::GOLD_LIGHT);
    label("显示模式", 640, 405, 19, Theme::TEXT_MAIN);
    mode_ = label("", 640, 368, 20, Theme::GOLD_LIGHT);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    button("切换全屏 / 窗口", 640, 316, 230, [this] {
        if (view()->isFullscreen()) view()->setWindowed(1280, 720);
        else view()->setFullscreen();
        view()->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);
        updateLabels();
    });
#endif
    label("仅保留全屏切换（无音乐 / 音量设置）", 640, 268, 14, Theme::TEXT_DIM);
    button("完成", 640, 232, 210, [this] { removeFromParent(); }, true);
    updateLabels();
    return true;
}
