#include "scene/MainMenuScene.h"

#include <functional>
#include <string>
#include <vector>

#include "scene/SceneRouter.h"
#include "scene/RunProgress.h"
#include "scene/RunSave.h"
#include "app/SettingsLayer.h"
#include "ui/Art.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

const float kPanelCenterX = 640.0f;
const float kPanelCenterY = 257.0f;
const float kPanelWidth = 416.0f;
const float kPanelHeight = 414.0f;

const float kButtonWidth = 356.0f;
const float kButtonHeight = 44.0f;

}  // namespace

Scene* MainMenuScene::createScene() {
    return MainMenuScene::create();
}

bool MainMenuScene::init() {
    if (!BaseScene::init()) {
        return false;
    }

    // 回到菜单或重新启动时，优先恢复磁盘上的冒险进度。
    if (RunSave::exists()) {
        RunSave::load(runProgress());
    }

    buildBackground();
    buildLogo();
    buildMenuPanel();
    buildFooter();
    return true;
}

void MainMenuScene::buildBackground() {
    Sprite* background = Art::cover("art/menu/bg_menu.jpg", _visible);
    if (background != nullptr) {
        addChild(background, -90);
    }

    // 顶部/底部/两侧压暗，保证 Logo 与菜单在亮色画面上也能看清
    DrawNode* shade = DrawNode::create();
    Theme::drawGradient(shade,
                        Rect(0.0f, 470.0f, _visible.width, 250.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f),
                        24);
    Theme::drawGradient(shade,
                        Rect(0.0f, 0.0f, _visible.width, 240.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        24);
    Theme::drawHorizontalGradient(shade,
                                  Rect(0.0f, 0.0f, 180.0f, _visible.height),
                                  Color4F(0.0f, 0.0f, 0.0f, 0.35f),
                                  Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                                  16);
    Theme::drawHorizontalGradient(shade,
                                  Rect(_visible.width - 180.0f, 0.0f, 180.0f, _visible.height),
                                  Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                                  Color4F(0.0f, 0.0f, 0.0f, 0.35f),
                                  16);
    addChild(shade, -80);
}

void MainMenuScene::buildLogo() {
    Sprite* logo = Art::sprite("art/menu/logo_title.png");
    if (logo != nullptr) {
        const float targetWidth = 420.0f;
        const float scale = targetWidth / logo->getContentSize().width;
        logo->setScale(scale);
        logo->setPosition(P(640.0f, 590.0f));
        logo->setOpacity(0);
        addChild(logo, 10);

        logo->runAction(Sequence::create(
            DelayTime::create(0.10f),
            Spawn::create(FadeIn::create(0.45f),
                          EaseOut::create(MoveBy::create(0.45f, Vec2(0.0f, 12.0f)), 2.0f),
                          nullptr),
            nullptr));
        return;
    }

    Label* title = Theme::labelOutline("SLAY THE SPIRE", 54.0f, Theme::GOLD, Color4F(0, 0, 0, 1), 4);
    title->setPosition(P(640.0f, 610.0f));
    addChild(title, 10);
}

void MainMenuScene::buildMenuPanel() {
    Node* panel = Theme::panel(Size(kPanelWidth, kPanelHeight),
                               18.0f,
                               Color4F(0.030f, 0.035f, 0.045f, 0.66f),
                               Theme::withAlpha(Theme::GOLD, 0.22f),
                               1.5f);
    panel->setPosition(P(kPanelCenterX, kPanelCenterY));
    addChild(panel, 5);

    struct MenuItem {
        const char* text;
        UiButton::Style style;
        std::function<void()> onClick;
    };

    std::vector<MenuItem> items;
    if (RunSave::exists()) {
        items.push_back({"继续游戏", UiButton::Style::Primary, []() {
            RunProgress& progress = runProgress();
            if (progress.characterId.empty()) {
                RunSave::load(progress);
            }
            if (progress.characterId.empty()) {
                SceneRouter::get().gotoCharacterSelect();
                return;
            }
            if (progress.pendingBattle) {
                SceneRouter::get().gotoBattle(progress.characterId);
            } else {
                SceneRouter::get().gotoMap();
            }
        }});
        items.push_back({"新游戏", UiButton::Style::Ghost, []() {
            SceneRouter::get().gotoCharacterSelect();
        }});
    } else {
        items.push_back({"开始游戏", UiButton::Style::Primary, []() {
            SceneRouter::get().gotoCharacterSelect();
        }});
    }

    items.push_back({"联机对战", UiButton::Style::Ghost, []() {
        SceneRouter::get().gotoRoom();
    }});
    items.push_back({"牌组", UiButton::Style::Ghost, []() {
        if (runProgress().deck.empty()) {
            Toast::show(Director::getInstance()->getRunningScene(), "先开始一局冒险");
        } else {
            SceneRouter::get().gotoDeck();
        }
    }});
    items.push_back({"图鉴", UiButton::Style::Ghost, []() {
        SceneRouter::get().gotoCompendium();
    }});
    items.push_back({"设置", UiButton::Style::Ghost, []() {
        SettingsLayer::open();
    }});
    items.push_back({"制作人员", UiButton::Style::Ghost, []() {
        Toast::show(Director::getInstance()->getRunningScene(),
                    "A 战斗规则 · B 内容 · C 界面 · D 工程与联机", 2.6f);
    }});
    items.push_back({"退出游戏", UiButton::Style::Danger, []() {
        Director::getInstance()->end();
    }});

    const int count = static_cast<int>(items.size());
    const float firstY = 432.0f;
    const float step = count >= 8 ? 47.0f : 54.0f;

    for (int i = 0; i < count; ++i) {
        UiButton* button = UiButton::create(items[i].text,
                                            Size(kButtonWidth, kButtonHeight),
                                            items[i].style,
                                            items[i].onClick);
        button->setName("menu." + std::to_string(i));
        button->setPosition(P(kPanelCenterX, firstY - step * i));
        button->setScale(0.0f);
        addChild(button, 10);
        button->runAction(Sequence::create(
            DelayTime::create(0.16f + 0.06f * i),
            EaseBackOut::create(ScaleTo::create(0.24f, 1.0f)),
            nullptr));
    }

    // 分隔线：与参考图一致，把"开始 / 联机"和其余功能分开
    const float dividerY = firstY - step * 1.5f;
    DrawNode* divider = DrawNode::create();
    divider->drawLine(P(kPanelCenterX - 170.0f, dividerY),
                      P(kPanelCenterX + 170.0f, dividerY),
                      Theme::withAlpha(Theme::GOLD, 0.32f));
    addChild(divider, 10);
}

void MainMenuScene::buildFooter() {
    Label* engine = Theme::label("Cocos2d-x 3.17.2 · 1280 × 720", 12.0f, Theme::TEXT_FAINT);
    engine->setAnchorPoint(Vec2(0.0f, 0.5f));
    engine->setPosition(P(24.0f, 22.0f));
    addChild(engine, 10);

    Label* version = Theme::label("v0.3 · 双人远征", 12.0f, Theme::TEXT_FAINT);
    version->setAnchorPoint(Vec2(1.0f, 0.5f));
    version->setPosition(P(1256.0f, 22.0f));
    addChild(version, 10);
}
