#include "ui/CardView.h"

#include <algorithm>

#include "ui/Art.h"
#include "ui/CardText.h"
#include "ui/Theme.h"

USING_NS_CC;

namespace {

const Size kCardSize(150.0f, 267.0f);

}  // namespace

const Size& CardView::cardSize() {
    return kCardSize;
}

CardView* CardView::create(const battle::Card& card, int handIndex,
                           const std::function<void(int)>& onClick,
                           bool upgraded) {
    CardView* view = new (std::nothrow) CardView();
    if (view != nullptr && view->init(card, handIndex, onClick, upgraded)) {
        view->autorelease();
        return view;
    }
    CC_SAFE_DELETE(view);
    return nullptr;
}

bool CardView::init(const battle::Card& card, int handIndex,
                    const std::function<void(int)>& onClick, bool upgraded) {
    if (!Node::init()) return false;

    _card = upgraded ? battle::upgradedCard(card) : card;
    _upgraded = upgraded;
    _faceCost = card.cost;
    _handIndex = handIndex;
    _onClick = onClick;
    setContentSize(kCardSize);

    _bg = DrawNode::create();
    addChild(_bg, 0);

    // 预渲染的完整卡面（暗金框 + 卡图 + 名称 + 描述）
    std::string facePath = "art/cards/full/" + card.id + ".png";
    Sprite* face = Art::sprite(facePath);
    if (face == nullptr) {
        // 没有新卡面时退回旧卡图，避免整张牌消失
        face = Art::sprite("art/cards/" + card.id + ".jpg");
    }
    if (face != nullptr) {
        const Size size = face->getContentSize();
        if (size.width > 0.0f && size.height > 0.0f) {
            face->setScale(kCardSize.width / size.width,
                           kCardSize.height / size.height);
        }
        addChild(face, 1);
        _face = face;
    }

    // 时之沙等减费牌的当前费用覆盖
    _costOverlay = DrawNode::create();
    _costOverlay->drawSolidCircle(Vec2::ZERO, 16.0f, 0.0f, 28, Color4F(0.05f, 0.04f, 0.03f, 1.0f));
    _costOverlay->drawCircle(Vec2::ZERO, 15.0f, 0.0f, 28, false, Color4F(0.87f, 0.68f, 0.36f, 1.0f));
    _costOverlay->setPosition(Vec2(-59.0f, 126.0f));
    _costOverlay->setVisible(false);
    addChild(_costOverlay, 5);
    _costLabel = Theme::label("", 19.0f, Theme::GOLD_LIGHT);
    _costLabel->setPosition(Vec2(-59.0f, 126.0f));
    _costLabel->setVisible(false);
    addChild(_costLabel, 6);

    buildUpgradedOverlay();
    if (_upgraded) {
        setActualCost(_card.cost);
    }

    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(true);
    touchListener->onTouchBegan = [this](Touch* touch, Event*) {
        if (!hitTest(touch->getLocation())) return false;
        _pressed = true;
        return true;
    };
    touchListener->onTouchMoved = [this](Touch* touch, Event*) {
        _pressed = hitTest(touch->getLocation());
    };
    touchListener->onTouchEnded = [this](Touch* touch, Event*) {
        const bool inside = hitTest(touch->getLocation());
        _pressed = false;
        if (inside && _onClick) _onClick(_handIndex);
    };
    touchListener->onTouchCancelled = [this](Touch*, Event*) { _pressed = false; };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);

    auto mouseListener = EventListenerMouse::create();
    mouseListener->onMouseMove = [this](EventMouse* event) {
        setHovered(hitTest(event->getLocationInView()));
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouseListener, this);

    redraw();
    return true;
}

void CardView::setPlayable(bool playable) {
    if (_playable == playable) return;
    _playable = playable;
    redraw();
}

void CardView::setActualCost(int cost) {
    _actualCost = cost;
    const bool show = cost >= 0 && cost != _faceCost;
    if (_costOverlay != nullptr) _costOverlay->setVisible(show);
    if (_costLabel != nullptr) {
        _costLabel->setVisible(show);
        if (show) {
            _costLabel->setString(std::to_string(cost));
            _costLabel->setColor(cost < _faceCost ? Color3B(160, 240, 170)
                                                  : Color3B(255, 170, 150));
        }
    }
}

void CardView::setSelected(bool selected) {
    if (_selected == selected) return;
    _selected = selected;
    redraw();
    if (_selected) {
        setLocalZOrder(150);
    } else {
        setLocalZOrder(_handIndex);
    }
    setPosition(_basePosition + Vec2(0.0f, (_selected ? 22.0f : 0.0f) + (_hovered ? 16.0f : 0.0f)));
}

void CardView::setBasePosition(const Vec2& position) {
    _basePosition = position;
    setPosition(position + Vec2(0.0f, (_selected ? 22.0f : 0.0f) + (_hovered ? 16.0f : 0.0f)));
}

void CardView::setHovered(bool hovered) {
    if (_hovered == hovered) return;
    _hovered = hovered;
    setScale(hovered ? 1.08f : 1.0f);
    if (!_selected) setLocalZOrder(hovered ? 160 : _handIndex);
    setPosition(_basePosition + Vec2(0.0f, (_selected ? 22.0f : 0.0f) + (hovered ? 16.0f : 0.0f)));
}

bool CardView::hitTest(const Vec2& worldPos) const {
    const Vec2 local = convertToNodeSpace(worldPos);
    return Rect(-kCardSize.width * 0.5f, -kCardSize.height * 0.5f,
                kCardSize.width, kCardSize.height).containsPoint(local);
}

void CardView::buildUpgradedOverlay() {
    if (!_upgraded) return;

    // 原卡面里的描述是烘焙在图片里的，升级后需要盖住旧文字并画上新数值。
    _upgradePanel = DrawNode::create();
    Theme::drawRoundedRect(_upgradePanel, Rect(-65.0f, -115.0f, 130.0f, 50.0f),
                           5.0f, Color4F(0.035f, 0.035f, 0.045f, 0.97f));
    _upgradePanel->drawRect(Vec2(-61.0f, -111.0f), Vec2(61.0f, -69.0f),
                            Color4F(0.64f, 0.49f, 0.26f, 0.85f));
    addChild(_upgradePanel, 3);

    std::string description = CardText::describe(_card);
    if (description.empty()) description = "已升级";

    float fontSize = 11.0f;
    if (description.size() > 42) fontSize = 9.0f;
    else if (description.size() > 30) fontSize = 10.0f;

    _upgradeDesc = Theme::label(description, fontSize, Theme::TEXT_MAIN);
    _upgradeDesc->setWidth(116.0f);
    _upgradeDesc->setAlignment(TextHAlignment::CENTER);
    _upgradeDesc->setLineHeight(fontSize + 2.0f);
    _upgradeDesc->setPosition(Vec2(0.0f, -89.0f));
    addChild(_upgradeDesc, 4);

    _upgradeBadge = Theme::labelOutline("已升级", 12.0f,
                                        Color4F(0.64f, 0.98f, 0.72f, 1.0f),
                                        Color4F(0.0f, 0.0f, 0.0f, 0.95f), 2);
    _upgradeBadge->setPosition(Vec2(39.0f, 115.0f));
    addChild(_upgradeBadge, 7);
}

void CardView::redraw() {
    if (_bg == nullptr) return;

    _bg->clear();
    if (_selected) {
        const Color4F glow = Theme::withAlpha(Theme::GOLD_LIGHT, 0.85f);
        Theme::drawRoundedRect(_bg, Rect(-kCardSize.width * 0.5f - 4.0f,
                                         -kCardSize.height * 0.5f - 4.0f,
                                         kCardSize.width + 8.0f, kCardSize.height + 8.0f),
                               12.0f, glow);
    } else if (_hovered) {
        Theme::drawRoundedRect(_bg, Rect(-kCardSize.width * 0.5f - 3.0f,
                                         -kCardSize.height * 0.5f - 3.0f,
                                         kCardSize.width + 6.0f, kCardSize.height + 6.0f),
                               11.0f, Theme::withAlpha(Theme::GOLD, 0.5f));
    }

    if (_face != nullptr) {
        if (_playable) {
            _face->setColor(Color3B::WHITE);
            _face->setOpacity(255);
        } else {
            _face->setColor(Color3B(150, 148, 146));
            _face->setOpacity(170);
        }
    }
}
