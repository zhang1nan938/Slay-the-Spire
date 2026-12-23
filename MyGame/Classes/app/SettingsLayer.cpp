#include "app/SettingsLayer.h"

#include "audio/include/AudioEngine.h"
#include "ui/Theme.h"
#include "ui/UiButton.h"
#include <algorithm>

USING_NS_CC;

namespace {
constexpr const char* kVolume = "lan.effectVolume";
int volume() {
    int value = UserDefault::getInstance()->getIntegerForKey(kVolume, 50);
    return (std::min)(100, (std::max)(0, value));
}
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
    const int level = volume();
    if (level > 0) experimental::AudioEngine::play2d("audio/click.wav", false, level / 100.0f);
}

void SettingsLayer::changeVolume(int step) {
    const int next = (std::max)(0, (std::min)(100, volume() + step));
    UserDefault::getInstance()->setIntegerForKey(kVolume, next);
    UserDefault::getInstance()->flush();
    updateLabels();
}

void SettingsLayer::updateLabels() {
    volume_->setString(std::to_string(volume()) + "%");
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

    auto panel = Theme::panel(Size(526, 360), 18, Theme::BG_BOTTOM, Theme::GOLD, 1.5f);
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
    label("游戏设置", 640, 485, 28, Theme::GOLD_LIGHT);
    label("按钮音量", 492, 416, 19, Theme::TEXT_MAIN);
    volume_ = label("", 732, 416, 21, Theme::GOLD_LIGHT);
    button("-", 640, 416, 54, [this] { changeVolume(-10); });
    button("+", 824, 416, 54, [this] { changeVolume(10); });
    label("显示模式", 492, 348, 19, Theme::TEXT_MAIN);
    mode_ = label("", 640, 348, 19, Theme::GOLD_LIGHT);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    button("切换模式", 784, 348, 134, [this] {
        if (view()->isFullscreen()) view()->setWindowed(1280, 720);
        else view()->setFullscreen();
        view()->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);
        updateLabels();
    });
#endif
    label("音量自动保存，重新启动时使用窗口模式", 640, 292, 14, Theme::TEXT_DIM);
    button("完成", 640, 236, 210, [this] { removeFromParent(); }, true);
    updateLabels();
    return true;
}
