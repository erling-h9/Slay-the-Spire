#include "ui/BattleFx.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <random>
#include <string>

#include "ui/Theme.h"

USING_NS_CC;

namespace {

Color4F toColor4F(const Color3B& color, float alpha) {
    return Color4F(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, alpha);
}

}  // namespace

void BattleFx::slash(Node* layer, const Vec2& pos, float angleDeg,
                     const Color3B& color, float scale, float delay) {
    if (layer == nullptr) return;

    DrawNode* node = DrawNode::create();
    // 外发光
    Vec2 glow[4] = {Vec2(-122.0f, 0.0f), Vec2(-8.0f, -24.0f),
                    Vec2(118.0f, 0.0f), Vec2(-8.0f, 24.0f)};
    node->drawSolidPoly(glow, 4, toColor4F(color, 0.20f));

    Vec2 mainSlash[4] = {Vec2(-96.0f, 0.0f), Vec2(-10.0f, -14.0f),
                         Vec2(92.0f, 0.0f), Vec2(-10.0f, 14.0f)};
    node->drawSolidPoly(mainSlash, 4, toColor4F(color, 0.95f));

    Vec2 thinSlash[4] = {Vec2(-120.0f, 0.0f), Vec2(-20.0f, -5.0f),
                         Vec2(118.0f, 0.0f), Vec2(-20.0f, 5.0f)};
    node->drawSolidPoly(thinSlash, 4, Color4F(1.0f, 0.97f, 0.85f, 0.85f));
    node->drawLine(Vec2(-108.0f, 0.0f), Vec2(104.0f, 0.0f),
                   Color4F(1.0f, 0.99f, 0.92f, 0.92f));

    node->setPosition(pos);
    node->setRotation(angleDeg);
    node->setScale(scale * 0.55f);
    node->setOpacity(0);
    node->runAction(Sequence::create(
        DelayTime::create((std::max)(0.0f, delay)),
        Spawn::create(FadeIn::create(0.025f),
                      ScaleTo::create(0.10f, scale * 1.22f), nullptr),
        Spawn::create(ScaleTo::create(0.06f, scale * 1.34f), FadeOut::create(0.12f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(node, 60);
}

void BattleFx::sparks(Node* layer, const Vec2& pos, const Color3B& color, int count, float delay) {
    if (layer == nullptr) return;

    Node* root = Node::create();
    root->setPosition(pos);
    std::mt19937 rng(20261214u);
    std::uniform_real_distribution<float> angleDist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speedDist(50.0f, 150.0f);
    std::uniform_real_distribution<float> radiusDist(2.0f, 5.0f);

    for (int i = 0; i < count; ++i) {
        const float angle = angleDist(rng);
        const float speed = speedDist(rng);
        const float radius = radiusDist(rng);
        DrawNode* spark = DrawNode::create();
        spark->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 12, toColor4F(color, 0.95f));
        spark->runAction(Sequence::create(
            Spawn::create(EaseOut::create(MoveBy::create(0.38f,
                                                         Vec2(std::cos(angle), std::sin(angle)) * speed), 2.0f),
                          FadeOut::create(0.40f), nullptr),
            RemoveSelf::create(), nullptr));
        root->addChild(spark);
    }
    root->runAction(Sequence::create(
        DelayTime::create((std::max)(0.0f, delay)),
        DelayTime::create(0.45f), RemoveSelf::create(), nullptr));
    layer->addChild(root, 61);
}

void BattleFx::impact(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* flash = DrawNode::create();
    flash->drawSolidCircle(Vec2::ZERO, 24.0f, 0.0f, 28, toColor4F(color, 0.55f));
    flash->drawSolidCircle(Vec2::ZERO, 12.0f, 0.0f, 24, Color4F(1.0f, 1.0f, 1.0f, 0.85f));
    flash->setPosition(pos);
    flash->setScale(0.5f);
    flash->runAction(Sequence::create(
        Spawn::create(ScaleTo::create(0.18f, 1.9f), FadeOut::create(0.22f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(flash, 59);
}

void BattleFx::blood(Node* layer, const Vec2& pos, int count) {
    if (layer == nullptr) return;

    Node* root = Node::create();
    root->setPosition(pos);

    DrawNode* splat = DrawNode::create();
    Vec2 splash[8] = {Vec2(-27.0f, -9.0f), Vec2(-8.0f, -25.0f),
                      Vec2(5.0f, -13.0f), Vec2(28.0f, -18.0f),
                      Vec2(16.0f, 2.0f), Vec2(21.0f, 19.0f),
                      Vec2(-5.0f, 10.0f), Vec2(-23.0f, 17.0f)};
    splat->drawSolidPoly(splash, 8, Color4F(0.56f, 0.035f, 0.035f, 0.88f));
    splat->drawSolidCircle(Vec2::ZERO, 15.0f, 0.0f, 20,
                           Color4F(0.76f, 0.06f, 0.05f, 0.55f));
    splat->setScale(0.35f);
    splat->setOpacity(0);
    splat->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.03f), ScaleTo::create(0.11f, 1.18f), nullptr),
        Spawn::create(ScaleTo::create(0.08f, 1.35f), FadeOut::create(0.18f), nullptr),
        RemoveSelf::create(), nullptr));
    root->addChild(splat, 0);

    std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)) ^ 0x9E3779B9u);
    std::uniform_real_distribution<float> angleDist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speedDist(34.0f, 112.0f);
    std::uniform_real_distribution<float> radiusDist(1.8f, 4.4f);
    const int drops = (std::max)(4, (std::min)(24, count));
    for (int i = 0; i < drops; ++i) {
        const float angle = angleDist(rng);
        const float speed = speedDist(rng);
        const float radius = radiusDist(rng);
        DrawNode* drop = DrawNode::create();
        drop->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 12,
                              toColor4F(i % 3 == 0 ? Color3B(160, 22, 22)
                                                   : Color3B(210, 38, 32),
                                        0.92f));
        const Vec2 direction(std::cos(angle), std::sin(angle));
        drop->runAction(Sequence::create(
            Spawn::create(EaseOut::create(MoveBy::create(0.24f,
                                                         direction * speed +
                                                         Vec2(0.0f, -14.0f)), 1.6f),
                          FadeOut::create(0.28f), nullptr),
            RemoveSelf::create(), nullptr));
        root->addChild(drop, 1);
    }

    root->runAction(Sequence::create(DelayTime::create(0.34f),
                                     RemoveSelf::create(), nullptr));
    layer->addChild(root, 62);
}

void BattleFx::damageNumber(Node* layer, const Vec2& pos, const std::string& text,
                            const Color3B& color, float fontSize) {
    if (layer == nullptr) return;

    Label* label = Theme::labelOutline(text, fontSize,
                                       Color4F(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 1.0f),
                                       Color4F(0.0f, 0.0f, 0.0f, 0.92f), 3);
    label->setPosition(pos + Vec2(0.0f, 56.0f));
    label->setScale(0.7f);
    label->runAction(Sequence::create(
        Spawn::create(EaseOut::create(ScaleTo::create(0.12f, 1.18f), 2.0f),
                      MoveBy::create(0.12f, Vec2(0.0f, 18.0f)), nullptr),
        Spawn::create(ScaleTo::create(0.12f, 1.0f),
                      EaseOut::create(MoveBy::create(0.38f, Vec2(0.0f, 38.0f)), 1.5f),
                      FadeOut::create(0.34f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(label, 90);
}

void BattleFx::shieldPulse(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* shield = DrawNode::create();
    Vec2 pts[6] = {Vec2(-42.0f, -46.0f), Vec2(42.0f, -46.0f), Vec2(56.0f, -4.0f),
                   Vec2(0.0f, 58.0f), Vec2(-56.0f, -4.0f), Vec2(-42.0f, -46.0f)};
    shield->drawSolidPoly(pts, 5, toColor4F(color, 0.30f));
    shield->drawPoly(pts, 5, false, toColor4F(color, 0.95f));
    // 外圈
    Vec2 ring[33];
    for (int i = 0; i < 33; ++i) {
        const float a = 6.2831853f * i / 32.0f;
        ring[i] = Vec2(std::cos(a) * 78.0f, std::sin(a) * 78.0f);
    }
    shield->drawPoly(ring, 32, true, toColor4F(color, 0.55f));
    shield->setPosition(pos);
    shield->setScale(0.65f);
    shield->setOpacity(0);
    shield->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.06f), ScaleTo::create(0.22f, 1.12f), nullptr),
        Spawn::create(ScaleTo::create(0.16f, 1.22f), FadeOut::create(0.18f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(shield, 62);
}

void BattleFx::ring(Node* layer, const Vec2& pos, const Color3B& color) {
    if (layer == nullptr) return;

    DrawNode* node = DrawNode::create();
    Vec2 outerPts[33];
    for (int i = 0; i < 33; ++i) {
        const float a = 6.2831853f * i / 32.0f;
        outerPts[i] = Vec2(std::cos(a) * 92.0f, std::sin(a) * 60.0f);
    }
    node->drawSolidCircle(Vec2::ZERO, 90.0f, 0.0f, 40, toColor4F(color, 0.16f));
    node->drawPoly(outerPts, 32, true, toColor4F(color, 0.85f));
    node->setPosition(pos);
    node->setScale(0.5f);
    node->setOpacity(0);
    node->runAction(Sequence::create(
        Spawn::create(FadeIn::create(0.08f), ScaleTo::create(0.26f, 1.35f), nullptr),
        Spawn::create(ScaleTo::create(0.20f, 1.55f), FadeOut::create(0.22f), nullptr),
        RemoveSelf::create(), nullptr));
    layer->addChild(node, 58);
}

void BattleFx::screenFlash(Node* layer, const Size& size, const Color4F& color) {
    if (layer == nullptr) return;

    DrawNode* flash = DrawNode::create();
    flash->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height), color);
    flash->runAction(Sequence::create(FadeOut::create(0.20f), RemoveSelf::create(), nullptr));
    layer->addChild(flash, 200);
}

void BattleFx::screenShake(Node* layer, float strength, float duration) {
    if (layer == nullptr || strength <= 0.0f) return;

    const int shakeTag = 0x5A17;
    layer->stopActionByTag(shakeTag);
    layer->setPosition(Vec2::ZERO);

    const float step = duration / 6.0f;
    Action* shake = Sequence::create(
        MoveBy::create(step, Vec2(strength, 0.0f)),
        MoveBy::create(step, Vec2(-strength * 2.0f, 0.0f)),
        MoveBy::create(step, Vec2(strength * 2.0f, 0.0f)),
        MoveBy::create(step, Vec2(-strength * 2.0f, 0.0f)),
        MoveBy::create(step, Vec2(strength, 0.0f)),
        MoveTo::create(step, Vec2::ZERO),
        nullptr);
    shake->setTag(shakeTag);
    layer->runAction(shake);
}
