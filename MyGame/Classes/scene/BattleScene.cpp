#include "scene/BattleScene.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <random>
#include <string>

#include "battle/Card.h"
#include "content/CardDatabase.h"
#include "content/EntityDatabase.h"
#include "scene/CharacterPresets.h"
#include "scene/RunProgress.h"
#include "scene/RunSave.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/BattleFx.h"
#include "ui/BattleHud.h"
#include "ui/BattleLogView.h"
#include "ui/CardText.h"
#include "ui/CardView.h"
#include "ui/Theme.h"
#include "ui/Toast.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

const float kHandY = 150.0f;

float enemyX(int index, int count) {
    if (count <= 1) return 880.0f;
    if (count == 2) return index == 0 ? 780.0f : 1040.0f;
    return 720.0f + index * 170.0f;
}

battle::EntityDefinition enemyDefinitionFor(const std::string& id) {
    if (id == "brute") return content::getBruteDefinition();
    if (id == "wet_conch") return content::getWetConchDefinition();
    if (id == "big_slime") return content::getBigSlimeDefinition();
    if (id == "small_slime") return content::getSmallSlimeDefinition();
    if (id == "sewer_clam") return content::getSewerClamDefinition();
    if (id == "strange_bird") return content::getStrangeBirdDefinition();
    if (id == "biter_first") return content::getBiterFirstDefinition();
    if (id == "biter_second") return content::getBiterSecondDefinition();
    if (id == "bell_monk") return content::getBellMonkDefinition();
    if (id == "eerie_coral") return content::getEerieCoralDefinition();
    if (id == "fault_robot") return content::getFaultRobotDefinition();
    if (id == "boss_bear") return content::getFinalBossDefinition("milk_dragon");
    if (id == "boss_gojo") return content::getFinalBossDefinition("sukuna");
    battle::EntityDefinition fallback;
    fallback.id = id;
    fallback.name = id;
    fallback.maxHealth = 30;
    return fallback;
}

// 估算这张牌应该播放几次斩击特效：多段牌按段数播放，高伤害单段牌额外追加斩击。
int visualHitCount(const battle::Card& card, int totalDamage) {
    int hits = 0;
    for (const auto& effect : card.effects) {
        if (effect.kind == battle::EffectKind::Damage ||
            effect.kind == battle::EffectKind::DamageAll ||
            effect.kind == battle::EffectKind::DamageThenBlockEqual ||
            effect.kind == battle::EffectKind::DamageWithMantra) {
            hits += (effect.repeat == battle::RepeatMode::Times)
                ? (std::max)(1, effect.times)
                : 1;
        }
    }
    if (hits == 0 && card.damage > 0) hits = 1;

    if (totalDamage >= 30) {
        hits = (std::max)(hits, 5);
    } else if (totalDamage > 0) {
        hits = (std::max)(hits, (totalDamage + 5) / 6);
    }
    return (std::min)(6, (std::max)(1, hits));
}

}  // namespace

Scene* BattleScene::createScene(const std::string& characterId) {
    BattleScene* scene = new (std::nothrow) BattleScene();
    if (scene != nullptr) {
        scene->_characterId = characterId;
        if (scene->init()) {
            scene->autorelease();
            return scene;
        }
    }
    CC_SAFE_DELETE(scene);
    return nullptr;
}

bool BattleScene::init() {
    if (!BaseScene::init()) return false;

    buildBackground();
    if (!startModel()) {
        Toast::show(this, "战斗初始化失败：请检查牌组与遗物数据");
        return true;
    }
    buildViews();
    buildHud();
    buildTopBar();
    refresh();
    appendLog("战斗开始：面对 " + std::to_string(_battle.getEnemies().size()) + " 名敌人。");
    appendLog("第 1 回合");
    return true;
}

void BattleScene::buildBackground() {
    if (Sprite* bg = Art::cover("art/battle/bg_battle.jpg", _visible)) {
        addChild(bg, -90);
    }

    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.34f));
    addChild(veil, -70);

    DrawNode* shade = DrawNode::create();
    Theme::drawGradient(shade, Rect(0.0f, _visible.height - 120.0f, _visible.width, 120.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f), 16);
    Theme::drawGradient(shade, Rect(0.0f, 0.0f, _visible.width, 260.0f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.55f),
                        Color4F(0.0f, 0.0f, 0.0f, 0.0f), 24);
    addChild(shade, -60);
}

void BattleScene::switchToDomainBackground() {
    if (_domainActive) return;
    _domainActive = true;

    Sprite* domain = Art::cover("art/battle/bg_shrine.jpg", _visible);
    if (domain != nullptr) {
        domain->setOpacity(0);
        addChild(domain, -89);
        domain->runAction(FadeIn::create(0.35f));
    }

    Label* label = Theme::labelOutline("领域展开 · 伏魔御厨子", 36.0f, Theme::GOLD_LIGHT,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.92f), 3);
    label->setPosition(P(640.0f, 360.0f));
    label->setOpacity(0);
    label->setScale(1.35f);
    label->runAction(Sequence::create(
        FadeIn::create(0.20f),
        DelayTime::create(1.05f),
        FadeOut::create(0.45f),
        RemoveSelf::create(), nullptr));
    addChild(label, 80);
}

bool BattleScene::startModel() {
    const CharacterPreset* preset = findCharacterPreset(_characterId);
    if (preset == nullptr) return false;
    RunProgress& progress = runProgress();
    const bool restoringBattle = progress.hasBattleSnapshot && progress.pendingBattle;
    if (restoringBattle) {
        progress.restoreBattleStart();
    }

    if (progress.characterId == preset->id && !progress.deck.empty()) {
        _run.characterId = preset->id;
        _run.maxHealth = progress.maxHealth;
        _run.playerHealth = progress.health;
        _run.deckCardIds = progress.deck;
        _run.deckCardUpgraded = progress.upgraded;
        if (_run.deckCardUpgraded.size() != _run.deckCardIds.size()) {
            _run.deckCardUpgraded.assign(_run.deckCardIds.size(), false);
        }
        _run.relicIds = progress.relics;
        _run.gold = progress.gold;
        _run.sukunaFingerCount = progress.sukunaFingerCount;
    } else {
        progress.reset(preset->id, preset->maxHealth, preset->deck, preset->relics);
        _run.characterId = preset->id;
        _run.maxHealth = preset->maxHealth;
        _run.playerHealth = preset->maxHealth;
        _run.deckCardIds = preset->deck;
        _run.deckCardUpgraded.assign(preset->deck.size(), false);
        _run.relicIds = preset->relics;
        _run.sukunaFingerCount = 0;
    }

    std::vector<std::string> enemyIds;
    if (restoringBattle) {
        enemyIds = progress.battleEnemyIds;
    } else {
        if (progress.pendingBoss) {
            enemyIds.push_back(preset->id == "sukuna" ? "boss_gojo" : "boss_bear");
        } else {
            const auto& encounter = progress.pendingElite
                ? eliteEncounterForBattle(progress.battlesFought)
                : encounterForBattle(progress.battlesFought);
            for (const auto& enemy : encounter) {
                enemyIds.push_back(enemy.id);
            }
        }
        // 记录这场战斗开始时的完整状态与敌人，失败重试/退出后继续都从这里恢复。
        progress.captureBattleStart(enemyIds);
        RunSave::save(progress);
    }

    std::vector<battle::EntityDefinition> enemyDefs;
    for (const std::string& enemyId : enemyIds) {
        enemyDefs.push_back(enemyDefinitionFor(enemyId));
    }

    const unsigned int battleSeed = std::random_device{}();
    if (!_battle.start(_run, enemyDefs, battleSeed)) return false;
    return true;
}

void BattleScene::buildViews() {
    const CharacterPreset* preset = findCharacterPreset(_characterId);
    if (preset == nullptr) return;

    _playerView = EntityView::create(preset->portrait, preset->name, 250.0f, true);
    _playerView->setPosition(P(250.0f, 470.0f));
    addChild(_playerView, 10);

    syncEnemyViews();

    _handLayer = Node::create();
    addChild(_handLayer, 20);

    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(false);
    touchListener->onTouchBegan = [](Touch*, Event*) { return true; };
    touchListener->onTouchEnded = [this](Touch* touch, Event*) {
        const Vec2 location = touch->getLocation();
        for (size_t i = 0; i < _enemyViews.size(); ++i) {
            if (_enemyViews[i]->worldBounds().containsPoint(location)) {
                onEnemyClicked(static_cast<int>(i));
                return;
            }
        }
        if (_selectedHand >= 0) {
            _selectedHand = -1;
            for (auto* card : _handViews) card->setSelected(false);
            Toast::show(this, "已取消选择");
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);

    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyReleased = [this](EventKeyboard::KeyCode code, Event*) {
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
            SceneRouter::get().gotoMainMenu();
        }
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
}

void BattleScene::buildHud() {
    _hud = BattleHud::create([this]() { onEndTurn(); },
                             [this]() { if (_logView) _logView->toggle(); });
    addChild(_hud, 30);

    _logView = BattleLogView::create();
    addChild(_logView, 40);

    const CharacterPreset* preset = findCharacterPreset(_characterId);
    if (preset != nullptr) _hud->setRelics(preset->relics);
}

void BattleScene::buildTopBar() {
    DrawNode* bar = DrawNode::create();
    bar->drawSolidRect(Vec2(0.0f, 664.0f), Vec2(_visible.width, 720.0f),
                       Color4F(0.03f, 0.035f, 0.045f, 0.72f));
    bar->drawLine(Vec2(0.0f, 664.0f), Vec2(_visible.width, 664.0f),
                  Theme::withAlpha(Theme::GOLD, 0.22f));
    addChild(bar, 5);

    UiButton* menu = UiButton::create("菜单", Size(92.0f, 34.0f), UiButton::Style::Ghost,
                                      []() { SceneRouter::get().gotoMainMenu(); });
    menu->setPosition(P(72.0f, 690.0f));
    addChild(menu, 31);

    Label* chapter = Theme::label("第一章 · 试炼", 15.0f, Theme::withAlpha(Theme::GOLD, 0.9f));
    chapter->setPosition(P(250.0f, 690.0f));
    addChild(chapter, 31);
}

void BattleScene::refresh() {
    if (_playerView == nullptr) return;

    const battle::TurnState& turn = _battle.getTurnState();
    const battle::CardPile& pile = _battle.getCardPile();

    _playerView->setData(makePlayerData());
    syncEnemyViews();
    for (size_t i = 0; i < _enemyViews.size(); ++i) {
        _enemyViews[i]->setData(makeEnemyData(i));
    }

    if (_hud != nullptr) {
        _hud->setEnergy(turn.energy, 3);
        _hud->setPiles(static_cast<int>(pile.getDrawPile().size()),
                       static_cast<int>(pile.getDiscardPile().size()));
        _hud->setRound(turn.round);
        _hud->setStance(_battle.getStance());
        _hud->setMantra(_battle.getMantra(), _battle.getTotalMantraGained());
        _hud->setPowers(_battle.getPowers());
        _hud->setPendingDeath(_battle.isPendingDeath());
        _hud->setPlayerTurn(turn.phase == battle::BattlePhase::PlayerTurn && !_resolving);
    }

    rebuildHand();
    checkResult();
}

void BattleScene::rebuildHand() {
    if (_handLayer == nullptr) return;
    _handLayer->removeAllChildren();
    _handViews.clear();

    const auto& hand = _battle.getCardPile().getHand();
    const battle::TurnState& turn = _battle.getTurnState();
    const bool canAct = turn.phase == battle::BattlePhase::PlayerTurn && !_resolving;

    for (size_t i = 0; i < hand.size(); ++i) {
        const battle::Card* definition = content::findCard(hand[i]);
        if (definition == nullptr) continue;

        const int actualCost = (std::max)(0,
            _battle.getHandCardCost(static_cast<std::size_t>(i)));
        const bool playable = canAct &&
            _battle.canPlayCardFromHand(static_cast<std::size_t>(i), -1);
        const bool upgraded = _battle.isHandCardUpgraded(i);
        CardView* view = CardView::create(*definition, static_cast<int>(i),
                                          [this](int index) { onCardClicked(index); },
                                          upgraded);
        view->setActualCost(actualCost);
        view->setPlayable(playable);
        _handLayer->addChild(view);
        _handViews.push_back(view);
    }

    layoutHand();
    if (_selectedHand >= 0 && _selectedHand < static_cast<int>(_handViews.size())) {
        _handViews[_selectedHand]->setSelected(true);
    } else {
        _selectedHand = -1;
    }
}

void BattleScene::layoutHand() {
    const int count = static_cast<int>(_handViews.size());
    if (count == 0) return;

    const float spacing = std::min(132.0f, 900.0f / std::max(1, count));
    const float total = spacing * (count - 1);
    const float half = (count - 1) * 0.5f;

    for (int i = 0; i < count; ++i) {
        const float x = 640.0f - total * 0.5f + spacing * i;
        const float normalized = half > 0.0f
            ? std::abs(static_cast<float>(i) - half) / half
            : 0.0f;
        const float y = kHandY + (1.0f - normalized) * 14.0f;
        const float angle = (static_cast<float>(i) - half) *
                            std::min(4.0f, 18.0f / std::max(1, count - 1));

        CardView* view = _handViews[i];
        view->setRotation(angle);
        view->setLocalZOrder(i);
        view->setBasePosition(P(x, y));
    }
}

void BattleScene::syncEnemyViews() {
    const auto& defs = _battle.getEnemyDefinitions();
    if (_enemyViews.size() == defs.size()) return;

    for (EntityView* view : _enemyViews) {
        if (view != nullptr) view->removeFromParent();
    }
    _enemyViews.clear();

    const int count = static_cast<int>(defs.size());
    for (int i = 0; i < count; ++i) {
        const float enemyHeight = defs[i].rank == battle::EnemyRank::Boss ? 300.0f : 230.0f;
        EntityView* enemy = EntityView::create(enemyPortrait(defs[i].id), defs[i].name,
                                               enemyHeight, false);
        enemy->setPosition(P(enemyX(i, count), 470.0f));
        addChild(enemy, 10);
        _enemyViews.push_back(enemy);
    }
}

EntityViewData BattleScene::makePlayerData() const {
    const battle::Combatant& player = _battle.getPlayer();
    const CharacterPreset* preset = findCharacterPreset(_characterId);

    EntityViewData data;
    data.name = preset ? preset->name : "玩家";
    data.health = player.health;
    data.maxHealth = _run.maxHealth;
    data.block = player.block;
    data.alive = player.health > 0;
    data.stance = _battle.getStance();

    if (player.strength > 0) data.statuses.push_back({battle::StatusKind::Strength, player.strength});
    if (player.dexterity > 0) data.statuses.push_back({battle::StatusKind::Dexterity, player.dexterity});
    if (player.vulnerable > 0) data.statuses.push_back({battle::StatusKind::Vulnerable, player.vulnerable});
    if (player.weak > 0) data.statuses.push_back({battle::StatusKind::Weak, player.weak});
    if (player.poison > 0) data.statuses.push_back({battle::StatusKind::Poison, player.poison});
    if (player.intangible > 0) data.statuses.push_back({battle::StatusKind::Intangible, player.intangible});
    if (player.platedArmor > 0) data.statuses.push_back({battle::StatusKind::PlatedArmor, player.platedArmor});
    if (player.burn > 0) data.statuses.push_back({battle::StatusKind::Burn, static_cast<int>(player.burn)});
    if (player.dust > 0) data.statuses.push_back({battle::StatusKind::Dust, static_cast<int>(player.dust)});
    return data;
}

EntityViewData BattleScene::makeEnemyData(std::size_t index) const {
    const auto& enemies = _battle.getEnemies();
    const auto& defs = _battle.getEnemyDefinitions();
    const auto& intents = _battle.getEnemyIntents();

    EntityViewData data;
    if (index >= enemies.size() || index >= defs.size()) return data;

    const battle::Combatant& enemy = enemies[index];
    data.name = defs[index].name;
    data.health = enemy.health;
    data.maxHealth = defs[index].maxHealth;
    data.block = enemy.block;
    data.alive = enemy.health > 0;

    if (enemy.strength > 0) data.statuses.push_back({battle::StatusKind::Strength, enemy.strength});
    if (enemy.vulnerable > 0) data.statuses.push_back({battle::StatusKind::Vulnerable, enemy.vulnerable});
    if (enemy.weak > 0) data.statuses.push_back({battle::StatusKind::Weak, enemy.weak});
    if (enemy.poison > 0) data.statuses.push_back({battle::StatusKind::Poison, enemy.poison});
    if (enemy.burn > 0) data.statuses.push_back({battle::StatusKind::Burn, static_cast<int>(enemy.burn)});
    if (enemy.dust > 0) data.statuses.push_back({battle::StatusKind::Dust, static_cast<int>(enemy.dust)});
    if (enemy.platedArmor > 0) data.statuses.push_back({battle::StatusKind::PlatedArmor, enemy.platedArmor});
    if (enemy.intangible > 0) data.statuses.push_back({battle::StatusKind::Intangible, enemy.intangible});

    data.intent.valid = enemy.health > 0;
    if (index < intents.size()) {
        const battle::EnemyIntentSpec& intent = intents[index];
        if (intent.hidden) {
            data.intent.valid = false;
            return data;
        }
        int total = 0;
        bool attacking = false;
        std::string damageText;
        for (const auto& action : intent.actions) {
            if (action.kind != battle::EnemyActionKind::Attack) continue;
            attacking = true;
            const int hits = (std::max)(1, action.hits);
            const int perHit = _battle.previewEnemyAttackDamage(index, action);
            total += perHit * hits;
            if (!damageText.empty()) damageText += " + ";
            damageText += std::to_string(perHit);
            if (hits > 1) {
                damageText += "×" + std::to_string(hits);
            }
        }
        data.intent.attacking = attacking;
        data.intent.damage = total;
        data.intent.text = intent.name.empty() ? (attacking ? "攻击" : "行动") : intent.name;
        if (attacking && !damageText.empty()) {
            data.intent.text += " " + damageText;
        }
    } else {
        data.intent.attacking = enemy.intentAttack;
        data.intent.damage = enemy.attackDamage;
        data.intent.text = enemy.intentAttack ? "攻击 " + std::to_string(enemy.attackDamage) : "蓄力";
    }
    return data;
}

void BattleScene::setEnemyIntents() {
}

void BattleScene::onCardClicked(int handIndex) {
    if (_resolving) return;
    if (_battle.getTurnState().phase != battle::BattlePhase::PlayerTurn) {
        Toast::show(this, "现在不是你的回合");
        return;
    }

    const auto& hand = _battle.getCardPile().getHand();
    if (handIndex < 0 || handIndex >= static_cast<int>(hand.size())) return;
    const battle::Card* card = content::findCard(hand[handIndex]);
    if (card == nullptr) return;

    const int actualCost = (std::max)(0,
        _battle.getHandCardCost(static_cast<std::size_t>(handIndex)));
    if (_battle.getTurnState().energy < actualCost) {
        Toast::show(this, "能量不足");
        return;
    }
    if (!_battle.canPlayCardFromHand(
            static_cast<std::size_t>(handIndex), -1)) {
        Toast::show(this, "现在不能打出这张牌");
        return;
    }

    if (CardText::needsTarget(*card)) {
        _selectedHand = handIndex;
        for (size_t i = 0; i < _handViews.size(); ++i) {
            _handViews[i]->setSelected(static_cast<int>(i) == handIndex);
        }
        Toast::show(this, "选择目标：点击一个敌人", 1.2f);
        return;
    }

    playCard(handIndex, -1);
}

void BattleScene::onEnemyClicked(int enemyIndex) {
    if (_selectedHand < 0) {
        Toast::show(this, "先选择一张牌", 1.0f);
        return;
    }
    playCard(_selectedHand, enemyIndex);
}

void BattleScene::playCard(int handIndex, int targetIndex,
                           const battle::CardPile::CardChoice* chimeraChoice) {
    if (_resolving) return;
    if (_battle.getTurnState().phase != battle::BattlePhase::PlayerTurn) {
        Toast::show(this, "现在不是你的回合");
        return;
    }

    const auto& hand = _battle.getCardPile().getHand();
    if (handIndex < 0 || handIndex >= static_cast<int>(hand.size())) return;
    const battle::Card* card = content::findCard(hand[handIndex]);
    if (card == nullptr) return;

    if (CardText::needsTarget(*card) && targetIndex < 0) {
        _selectedHand = handIndex;
        for (size_t i = 0; i < _handViews.size(); ++i) {
            _handViews[i]->setSelected(static_cast<int>(i) == handIndex);
        }
        Toast::show(this, "这张牌需要先选择目标", 1.2f);
        return;
    }

    if (card->id == "domain_chimera" && chimeraChoice == nullptr &&
        !_battle.getChimeraChoices().empty()) {
        showChimeraChoice(handIndex);
        return;
    }

    const std::string name = card->name;
    std::vector<int> enemyHpBefore;
    for (const auto& enemy : _battle.getEnemies()) enemyHpBefore.push_back(enemy.health);
    const int playerHpBefore = _battle.getPlayer().health;
    const int playerBlockBefore = _battle.getPlayer().block;
    const battle::StanceKind stanceBefore = _battle.getStance();

    const battle::PlayCardResult result =
        _battle.playCardFromHand(handIndex, targetIndex, chimeraChoice);
    switch (result) {
        case battle::PlayCardResult::Success: {
            _selectedHand = -1;
            appendLog("你打出【" + name + "】");
            refresh();

            if (card->id == "domain_shrine") {
                switchToDomainBackground();
            }

            if (card->type == battle::CardType::Attack && _playerView != nullptr) {
                _playerView->playAttackLunge();
            }

            // 出牌命中特效
            bool hitAny = false;
            int maxHitDamage = 0;
            const auto& enemies = _battle.getEnemies();
            for (size_t i = 0; i < enemies.size() && i < enemyHpBefore.size()
                                && i < _enemyViews.size(); ++i) {
                const int delta = enemyHpBefore[i] - enemies[i].health;
                if (delta <= 0) continue;
                hitAny = true;
                maxHitDamage = (std::max)(maxHitDamage, delta);
                _enemyViews[i]->playHit();
                const Vec2 pos = _enemyViews[i]->getPosition() + Vec2(0.0f, 20.0f);
                const int visualHits = visualHitCount(*card, delta);
                const bool heavy = delta >= 15;
                const Color3B slashColor = heavy ? Color3B(255, 190, 110)
                                                : Color3B(255, 220, 165);
                const float baseAngle = (i % 2 == 0) ? -20.0f : 18.0f;
                const float angleStep = visualHits > 1 ? 25.0f : 0.0f;
                for (int hit = 0; hit < visualHits; ++hit) {
                    const float offset = (hit - (visualHits - 1) * 0.5f);
                    const float angle = baseAngle + offset * angleStep +
                                        ((hit % 2 == 0) ? -6.0f : 6.0f);
                    const float delay = (hit / 2) * 0.07f;
                    BattleFx::slash(this,
                                    pos + Vec2((hit % 2 == 0 ? -7.0f : 7.0f),
                                               (hit % 3 == 0 ? -5.0f : 5.0f)),
                                    angle, slashColor,
                                    heavy ? 1.16f : 0.95f, delay);
                    BattleFx::sparks(this, pos, slashColor,
                                     heavy ? 8 : 5, delay + 0.03f);
                }
                BattleFx::impact(this, pos, heavy ? Color3B(255, 175, 100)
                                                 : Color3B(255, 205, 140));
                BattleFx::blood(this, pos, heavy ? 18 : 12);
                if (heavy) {
                    BattleFx::ring(this, pos, Color3B(255, 180, 110));
                }
                BattleFx::damageNumber(this, pos, "-" + std::to_string(delta),
                                       heavy ? Color3B(255, 210, 140)
                                             : Color3B(255, 226, 170),
                                       heavy ? 42.0f : 34.0f);
            }

            const int playerLoss = playerHpBefore - _battle.getPlayer().health;
            const int playerGain = _battle.getPlayer().health - playerHpBefore;
            if (playerLoss > 0) {
                const Vec2 pos = _playerView->getPosition();
                BattleFx::damageNumber(this, pos, "-" + std::to_string(playerLoss),
                                       Color3B(255, 120, 100), 32.0f);
                BattleFx::impact(this, pos, Color3B(230, 90, 70));
                BattleFx::blood(this, pos, 14);
            } else if (playerGain > 0) {
                const Vec2 pos = _playerView->getPosition();
                BattleFx::damageNumber(this, pos, "+" + std::to_string(playerGain),
                                       Color3B(140, 230, 150), 30.0f);
            }

            const int blockGain = _battle.getPlayer().block - playerBlockBefore;
            if (blockGain > 0) {
                const Vec2 pos = _playerView->getPosition();
                BattleFx::shieldPulse(this, pos, Color3B(130, 190, 255));
                BattleFx::damageNumber(this, pos + Vec2(0.0f, -34.0f),
                                       "+" + std::to_string(blockGain) + " 护甲",
                                       Color3B(150, 200, 255), 24.0f);
            }

            if (_battle.getStance() != stanceBefore) {
                const bool wrath = _battle.getStance() == battle::StanceKind::Wrath;
                BattleFx::ring(this, _playerView->getPosition(),
                               wrath ? Color3B(255, 140, 90) : Color3B(140, 210, 255));
            }

            if (hitAny) {
                const float flashAlpha = 0.10f +
                    (std::min)(0.12f, static_cast<float>(maxHitDamage) * 0.004f);
                BattleFx::screenFlash(this, _visible,
                                      Color4F(1.0f, 0.92f, 0.75f, flashAlpha));
                if (maxHitDamage >= 20) {
                    BattleFx::screenShake(this,
                                          5.5f + (std::min)(4.5f, maxHitDamage * 0.12f));
                }
            }
            break;
        }
        case battle::PlayCardResult::NotEnoughEnergy:
            Toast::show(this, "能量不足");
            break;
        case battle::PlayCardResult::InvalidState:
            Toast::show(this, "现在不能打出这张牌");
            break;
        case battle::PlayCardResult::InvalidCard:
            Toast::show(this, "这张牌无法打出");
            break;
    }
}

void BattleScene::showChimeraChoice(int handIndex) {
    const auto choices = _battle.getChimeraChoices();
    if (choices.empty()) return;

    Node* overlay = Node::create();
    overlay->setPosition(Vec2::ZERO);
    addChild(overlay, 110);

    DrawNode* shade = DrawNode::create();
    shade->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                         Color4F(0.0f, 0.0f, 0.0f, 0.78f));
    overlay->addChild(shade, 0);

    auto blocker = EventListenerTouchOneByOne::create();
    blocker->setSwallowTouches(true);
    blocker->onTouchBegan = [](Touch*, Event*) { return true; };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(blocker, overlay);

    Label* title = Theme::labelOutline("嵌合暗翳庭 · 选择一张十影牌",
                                       32.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 2);
    title->setPosition(P(640.0f, 630.0f));
    overlay->addChild(title, 3);

    Label* subtitle = Theme::label("选中的牌加入手牌，并在本回合可以免费打出。",
                                   15.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 590.0f));
    overlay->addChild(subtitle, 3);

    const int count = static_cast<int>(choices.size());
    const float spacing = (std::min)(230.0f, 1080.0f / static_cast<float>((std::max)(1, count)));
    const float startX = 640.0f - spacing * static_cast<float>(count - 1) * 0.5f;
    for (int i = 0; i < count; ++i) {
        const battle::Card* def = content::findCard(choices[static_cast<std::size_t>(i)].id);
        if (def == nullptr) continue;
        const battle::CardPile::CardChoice choice = choices[static_cast<std::size_t>(i)];
        CardView* view = CardView::create(*def, i,
            [this, overlay, handIndex, choice](int) {
                overlay->removeFromParent();
                playCard(handIndex, -1, &choice);
            });
        view->setScale(0.86f);
        view->setBasePosition(P(startX + spacing * static_cast<float>(i), 380.0f));
        overlay->addChild(view, 4);
    }

    UiButton* cancel = UiButton::create("取消", Size(140.0f, 44.0f),
                                        UiButton::Style::Ghost,
                                        [overlay]() { overlay->removeFromParent(); });
    cancel->setPosition(P(640.0f, 110.0f));
    overlay->addChild(cancel, 5);
}

void BattleScene::onEndTurn() {
    if (_resolving || _battle.isFinished()) return;
    if (_battle.getTurnState().phase != battle::BattlePhase::PlayerTurn) return;

    _resolving = true;
    _selectedHand = -1;
    appendLog("—— 结束回合 ——");
    _battle.endPlayerTurn();
    refresh();

    scheduleOnce([this](float) {
        const auto& enemies = _battle.getEnemies();
        const auto& intents = _battle.getEnemyIntents();
        for (size_t i = 0; i < _enemyViews.size() && i < enemies.size(); ++i) {
            if (enemies[i].health > 0 && enemies[i].intentAttack) {
                _enemyViews[i]->playAttackLunge();
                if (_playerView) {
                    _playerView->playHit();
                    const Vec2 pos = _playerView->getPosition() + Vec2(0.0f, 12.0f);
                    int hits = 1;
                    if (i < intents.size()) {
                        int actionHits = 0;
                        for (const auto& action : intents[i].actions) {
                            if (action.kind == battle::EnemyActionKind::Attack) {
                                actionHits += (std::max)(1, action.hits);
                            }
                        }
                        if (actionHits > 0) hits = actionHits;
                    }
                    hits = (std::min)(6, hits);
                    for (int hit = 0; hit < hits; ++hit) {
                        const float offset = hit - (hits - 1) * 0.5f;
                        BattleFx::slash(this, pos + Vec2((hit % 2 == 0 ? -6.0f : 6.0f),
                                                         (hit % 3 == 0 ? -4.0f : 4.0f)),
                                        22.0f + offset * 26.0f,
                                        Color3B(240, 130, 96), 0.9f,
                                        (hit / 2) * 0.07f);
                        BattleFx::sparks(this, pos, Color3B(240, 130, 96),
                                         5, (hit / 2) * 0.07f + 0.02f);
                    }
                    BattleFx::impact(this, pos, Color3B(235, 110, 80));
                }
            }
        }
    }, 0.55f, "enemy_attack");

    scheduleOnce([this](float) { resolveEnemyTurn(); }, 1.45f, "enemy_resolve");
}

void BattleScene::resolveEnemyTurn() {
    const int before = _battle.getPlayer().health;
    const int blockBefore = _battle.getPlayer().block;
    _battle.runEnemyTurn();
    const int after = _battle.getPlayer().health;
    if (after < before) {
        appendLog("敌人合计造成 " + std::to_string(before - after) + " 点伤害");
        if (_playerView != nullptr) {
            const Vec2 pos = _playerView->getPosition();
            BattleFx::damageNumber(this, pos, "-" + std::to_string(before - after),
                                   Color3B(255, 110, 90), 36.0f);
            BattleFx::screenFlash(this, _visible, Color4F(0.75f, 0.10f, 0.06f, 0.20f));
            BattleFx::blood(this, pos, 16);
            if (before - after >= 10) {
                BattleFx::screenShake(this,
                                      4.0f + (std::min)(4.0f, (before - after) * 0.15f));
            }
        }
    } else if (blockBefore > 0 && _playerView != nullptr) {
        BattleFx::shieldPulse(this, _playerView->getPosition(), Color3B(130, 190, 255));
    }

    if (_battle.isFinished()) {
        _resolving = false;
        refresh();
        return;
    }

    setEnemyIntents();
    _resolving = false;
    refresh();
    appendLog("第 " + std::to_string(_battle.getTurnState().round) + " 回合");
}

void BattleScene::checkResult() {
    if (!_battle.isFinished() || _resultShown) return;
    _resultShown = true;
    const bool won = _battle.getResult() == battle::BattleResult::PlayerWon;
    _battle.writeBackToRun(_run);

    RunProgress& progress = runProgress();
    progress.characterId = _run.characterId;
    progress.maxHealth = _run.maxHealth;
    progress.health = _run.playerHealth;
    progress.deck = _run.deckCardIds;
    progress.upgraded = _run.deckCardUpgraded;
    if (progress.upgraded.size() != progress.deck.size()) {
        progress.upgraded.resize(progress.deck.size(), false);
    }
    progress.relics = _run.relicIds;
    progress.gold = _run.gold;
    progress.sukunaFingerCount = _run.sukunaFingerCount;
    progress.battlesFought += 1;
    if (won) {
        progress.pendingBattle = false;
        progress.pendingElite = false;
        progress.pendingBoss = false;
        progress.clearBattleStart();
        RunSave::save(progress);
    }

    if (won) appendLog("战斗胜利！");
    else appendLog("你倒下了……");
    scheduleOnce([this, won](float) {
        if (won) showReward();
        else showResult(false);
    }, 0.5f, "result");
}

void BattleScene::showReward() {
    std::vector<const battle::Card*> pool;
    const std::string& characterId = runProgress().characterId;
    for (const auto& card : content::getAllCards()) {
        if (card.rarity == battle::CardRarity::Starter) continue;
        if (card.id == "milk_egg_card" || card.id == "strike" || card.id == "defend") continue;
        if (!card.characterId.empty() && card.characterId != characterId) continue;
        pool.push_back(&card);
    }
    std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    std::shuffle(pool.begin(), pool.end(), rng);

    // 奖励界面打开时隐藏敌人立绘，避免大图压在奖励卡牌上方。
    for (EntityView* view : _enemyViews) {
        if (view != nullptr) view->setVisible(false);
    }

    DrawNode* overlay = DrawNode::create();
    overlay->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                           Color4F(0.0f, 0.0f, 0.0f, 0.76f));
    addChild(overlay, 500);

    auto blocker = EventListenerTouchOneByOne::create();
    blocker->setSwallowTouches(true);
    blocker->onTouchBegan = [](Touch*, Event*) { return true; };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(blocker, overlay);

    Label* title = Theme::labelOutline("战斗胜利 · 选择一张奖励牌", 36.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 2);
    title->setPosition(P(640.0f, 640.0f));
    addChild(title, 503);

    Label* subtitle = Theme::label("点击卡牌加入牌组，或跳过；下一场战斗会使用新牌组。", 15.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 595.0f));
    addChild(subtitle, 503);

    const int count = (std::min)(3, static_cast<int>(pool.size()));
    for (int i = 0; i < count; ++i) {
        const std::string cardId = pool[static_cast<size_t>(i)]->id;
        CardView* view = CardView::create(*pool[static_cast<size_t>(i)], i,
                                          [this, cardId](int) {
                                              RunProgress& progress = runProgress();
                                              progress.deck.push_back(cardId);
                                              progress.upgraded.push_back(false);
                                              _run.deckCardIds.push_back(cardId);
                                              appendLog("获得奖励牌：" + cardId);
                                              RunSave::save(progress);
                                              SceneRouter::get().gotoMap();
                                          });
        view->setScale(1.15f);
        view->setBasePosition(P(360.0f + i * 280.0f, 380.0f));
        view->setBaseZOrder(504 + i);
        addChild(view, 504 + i);
    }

    UiButton* skip = UiButton::create("跳过奖励", Size(180.0f, 48.0f), UiButton::Style::Ghost,
                                      []() { SceneRouter::get().gotoMap(); });
    skip->setPosition(P(640.0f, 110.0f));
    addChild(skip, 505);
}

void BattleScene::showResult(bool won) {
    DrawNode* overlay = DrawNode::create();
    overlay->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                           Color4F(0.0f, 0.0f, 0.0f, 0.72f));
    addChild(overlay, 100);

    auto blocker = EventListenerTouchOneByOne::create();
    blocker->setSwallowTouches(true);
    blocker->onTouchBegan = [](Touch*, Event*) { return true; };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(blocker, overlay);

    Node* panel = Theme::panel(Size(540.0f, 320.0f), 18.0f,
                               Color4F(0.06f, 0.07f, 0.09f, 0.97f),
                               Theme::withAlpha(Theme::GOLD, 0.5f), 2.0f);
    panel->setPosition(P(640.0f, 360.0f));
    addChild(panel, 101);

    Label* title = Theme::label(won ? "胜  利" : "失  败", 42.0f,
                                won ? Theme::GOLD : Theme::DANGER);
    title->setPosition(P(640.0f, 440.0f));
    addChild(title, 102);

    Label* detail = Theme::label(won ? "你通过了这一场试炼。" : "再调整一下牌组，回来复仇。",
                                 15.0f, Theme::TEXT_DIM);
    detail->setPosition(P(640.0f, 390.0f));
    addChild(detail, 102);

    if (won) {
        UiButton* toMap = UiButton::create("返回地图", Size(190.0f, 54.0f),
                                           UiButton::Style::Primary,
                                           []() { SceneRouter::get().gotoMap(); });
        toMap->setPosition(P(540.0f, 300.0f));
        addChild(toMap, 102);
    } else {
        UiButton* retry = UiButton::create("再试一次", Size(190.0f, 54.0f),
                                           UiButton::Style::Primary, [this]() {
                                               Director::getInstance()->replaceScene(
                                                   BattleScene::createScene(_characterId));
                                           });
        retry->setPosition(P(540.0f, 300.0f));
        addChild(retry, 102);
    }

    UiButton* toMenu = UiButton::create("返回主菜单", Size(190.0f, 54.0f),
                                        UiButton::Style::Ghost,
                                        []() { SceneRouter::get().gotoMainMenu(); });
    toMenu->setPosition(P(740.0f, 300.0f));
    addChild(toMenu, 102);
}

void BattleScene::appendLog(const std::string& text) {
    if (_logView != nullptr) _logView->append(text);
}
