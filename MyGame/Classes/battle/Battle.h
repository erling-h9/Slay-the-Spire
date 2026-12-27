#pragma once

#include "CardEffect.h"
#include "CardPile.h"
#include "TurnState.h"
#include "EntityDefinition.h"
#include "BattleObserver.h"
#include "RunState.h"
#include "content/EntityDatabase.h"
#include "content/CardDatabase.h"
#include "content/RelicDefinition.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace net {
class CoopBattle;
}

namespace battle {

enum class BattleResult {
    None,
    PlayerWon,
    PlayerLost
};

class Battle {
public:
    Battle() = default;

    Battle(const Battle&) = delete;
    Battle& operator=(const Battle&) = delete;

    void setObserver(BattleObserver* observer)
    {
        observer_ = observer;
    }

    bool start(
        const RunState& run,
        const std::vector<EntityDefinition>& enemyDefinitions,
        unsigned int seed)
    {
        if (resolving_) return false;

        if (run.maxHealth <= 0 ||
            run.playerHealth <= 0 ||
            run.playerHealth > run.maxHealth ||
            enemyDefinitions.empty()) {
            return false;
        }

        for (const auto& definition : enemyDefinitions) {
            if (!validEnemyDefinition(definition)) {
                return false;
            }
        }

        if (run.deckCardUpgraded.size() > run.deckCardIds.size()) return false;

        for (const auto& id : run.deckCardIds) {
            const Card* card = content::findCard(id);

            if (!card || !validCard(*card)) {
                return false;
            }

            // 角色专属牌不能混入其他角色的牌组；空归属表示通用基础牌。
            if (!card->characterId.empty() &&
                card->characterId != run.characterId) {
                return false;
            }
        }

        // 按 ID 查遗物定义，不再只允许 milk_egg。
        // 同一遗物本场只允许携带一件。
        std::set<std::string> uniqueRelics;

        for (const auto& id : run.relicIds) {
            const auto* relic = content::findRelic(id);

            if (!relic ||
                relic->everyN <= 0 ||
                !uniqueRelics.insert(id).second) {
                return false;
            }

            if (!relic->requiredCharacterId.empty() &&
                relic->requiredCharacterId != run.characterId) {
                return false;
            }

            for (const auto& effect : relic->effects) {
                if (effect.amount < 0 || effect.amount > 1000) {
                    return false;
                }

                if (effect.kind ==
                    content::RelicEffectKind::AddCardToHand) {
                    const Card* generated =
                        content::findCard(effect.cardId);

                    if (!generated || !validCard(*generated)) {
                        return false;
                    }
                }
            }
        }

        // 所有检查通过后才重新初始化战斗。
        resolving_ = true;

        playerDefinition_.id = run.characterId;
        playerDefinition_.name = run.characterId;
        playerDefinition_.maxHealth = run.maxHealth;

        enemyDefinitions_ = enemyDefinitions;
        player_ = Combatant(run.playerHealth);

        enemies_.clear();

for (const auto& definition : enemyDefinitions_) {
    enemies_.emplace_back(definition.maxHealth);

    Combatant& enemy = enemies_.back();
    enemy.platedArmor = (std::max)(0, definition.initialPlatedArmor);
    enemy.artifact = (std::max)(0, definition.initialArtifact);
    enemy.delayedStrength = 0;
    enemy.delayedBlock = 0;
    enemy.delayedIntangible = 0;
}

        enemyPatternPositions_.assign(enemies_.size(), 0);
        enemyPhaseTwo_.assign(enemies_.size(), false);
        currentEnemyIntents_.assign(enemies_.size(), EnemyIntentSpec{});
        enemyDamageTakenThisPlayerTurn_.assign(enemies_.size(), 0);
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            planEnemyIntent(i, false);
        }
        turn_ = TurnState{};
        turn_.round = 1;
        maxEnergy_ = (std::max)(0, run.maxEnergy);
        sukunaFingerCount_ = run.sukunaFingerCount;
        sukunaBattleStartCount_ = sukunaFingerCount_;
        if (sukunaFingerCount_ >= 10) maxEnergy_ = (std::max)(maxEnergy_, 4);
        turn_.energy = maxEnergy_;
        turn_.phase = BattlePhase::PlayerTurn;

        stance_ = StanceKind::None;
        mantra_ = 0;
        totalMantraGained_ = 0;
        pendingDeath_ = false;
        extraTurnRequested_ = false;
        powers_.clear();
        powerValues_.clear();
        powerCounters_.clear();
        slashPlayedThisTurn_ = 0;
        nextSlashBoost_ = false;
        mahoragaPlayedThisBattle_ = false;
        activeSlashDamageMultiplier_ = 1.0;
        nextAttackBonus_ = 0;
        activeAttackDamageBonus_ = 0;
        rejectWithHandBonus_.assign(enemies_.size(), 0);
        delayedEnergyNextTurn_ = 0;
        delayedDrawNextTurn_ = 0;
        playerCardsPlayedThisTurn_ = 0;
        result_ = BattleResult::None;
        sukunaRewardsProcessed_ = false;

        relicIds_ = run.relicIds;

        // 每件遗物独立计数，新战斗清零。
        relicCounters_.assign(relicIds_.size(), 0);

        random_.seed(seed);

        permanentDeckIds_ = run.deckCardIds;
        deckUpgraded_ = run.deckCardUpgraded;
        deckUpgraded_.resize(permanentDeckIds_.size(), false);
        pile_.initialize(run.deckCardIds, seed,
            [this](std::size_t index, const std::string& id) {
                const Card* card = content::findCard(id);
                return card && effectiveInnate(*card, deckUpgraded_[index]);
            });
        pile_.drawOpeningHand();

        // 初始抽牌完成后，触发战斗开始遗物。
        triggerRelics(content::RelicTrigger::BattleStart);

        notify(BattleEvent::BattleStarted);
        publishState();

        resolving_ = false;
        return true;
    }

    // 保留原来的双参数启动入口。
    bool start(
        const EntityDefinition& playerDef,
        const EntityDefinition& enemyDef)
    {
        RunState run;
        run.characterId = playerDef.id;
        run.maxHealth = playerDef.maxHealth;
        run.playerHealth = playerDef.maxHealth;

        run.deckCardIds = {
            "strike", "strike", "strike", "strike", "strike",
            "defend", "defend", "defend", "defend", "defend"
        };

        const bool ok = start(run, {enemyDef}, 1u);

        if (ok) {
            playerDefinition_ = playerDef;
        }

        return ok;
    }

    const Combatant& getPlayer() const
    {
        return player_;
    }

    const std::vector<Combatant>& getEnemies() const
    {
        return enemies_;
    }

    const TurnState& getTurnState() const
    {
        return turn_;
    }

    const CardPile& getCardPile() const
    {
        return pile_;
    }

    int getHandCardCost(std::size_t handIndex) const
    {
        const auto& hand = pile_.getHand();
        if (handIndex >= hand.size()) return -1;
        const Card* definition = content::findCard(hand[handIndex]);
        if (!definition) return -1;
        const Card card = resolveCard(*definition, pile_.getHandInstance(handIndex));
        if (pile_.isHandCardFreeThisTurn(handIndex)) return 0;
        if (card.isXCost) return (std::max)(0, turn_.energy);
        int cost = card.cost;
        if (card.id == "world_slash" && mahoragaPlayedThisBattle_) {
            cost = 1;
        }
        if (hasTag(card, "slash")) {
            cost = cappedAdd(cost, powerCount("vow_slash"));
        }
        return (std::max)(0, cost + pile_.getHandCostDelta(handIndex));
    }

    bool canPlayCardFromHand(std::size_t handIndex, int targetIndex = -1) const
    {
        if (turn_.phase != BattlePhase::PlayerTurn ||
            isFinished() || resolving_) {
            return false;
        }
        const auto& hand = pile_.getHand();
        if (handIndex >= hand.size()) return false;
        const Card* definition = content::findCard(hand[handIndex]);
        if (!definition || !validCard(*definition)) return false;
        const Card card = resolveCard(
            *definition, pile_.getHandInstance(handIndex));
        if (card.id == "signature_move" &&
            !onlyAttackInHand(handIndex)) {
            return false;
        }
        const auto effects = effectiveEffects(card);
        for (const auto& effect : effects) {
            if (targetIndex >= 0 &&
                needsSingleTarget(card, effect) &&
                !liveTarget(targetIndex)) {
                return false;
            }
        }
        return turn_.energy >= getHandCardCost(handIndex);
    }

    bool isHandCardUpgraded(std::size_t handIndex) const
    {
        const CardPile::InstanceId instance = pile_.getHandInstance(handIndex);
        return instance < deckUpgraded_.size() && deckUpgraded_[instance];
    }

    std::vector<CardPile::CardChoice> getChimeraChoices() const
    {
        if (turn_.phase != BattlePhase::PlayerTurn || isFinished() || resolving_)
            return {};
        return pile_.findChoices([](const std::string& id) {
            const Card* card = content::findCard(id);
            return card && hasTag(*card, "ten_shadows");
        });
    }

    StanceKind getStance() const
    {
        return stance_;
    }

    int getMantra() const { return mantra_; }
    int getTotalMantraGained() const { return totalMantraGained_; }
    bool isPendingDeath() const { return pendingDeath_; }

    const std::vector<std::string>& getPowers() const
    {
        return powers_;
    }

    void gainMantra(int amount)
    {
        if (amount <= 0) return;
        mantra_ += amount;
        totalMantraGained_ += amount;
        while (mantra_ >= 10) {
            mantra_ -= 10;
            enterStance(StanceKind::Divinity);
        }
    }

    BattleResult getResult() const
    {
        return result_;
    }

    bool isFinished() const
    {
        return turn_.phase == BattlePhase::Finished;
    }

    const EntityDefinition& getPlayerDefinition() const
    {
        return playerDefinition_;
    }

    const EntityDefinition& getEnemyDefinition() const
    {
        return enemyDefinitions_.at(0);
    }

    // 旧日志兼容接口；多敌人界面使用 getEnemies()。
    const Combatant& getEnemy() const
    {
        return enemies_.at(0);
    }

    const std::vector<std::string>& getRelicIds() const
    {
        return relicIds_;
    }

    // 与 getRelicIds() 的位置一一对应。
    // 值表示距上一次触发后，累计了多少次符合条件的事件。
    const std::vector<int>& getRelicCounters() const
    {
        return relicCounters_;
    }

    const std::vector<EntityDefinition>& getEnemyDefinitions() const
    {
        return enemyDefinitions_;
    }

    const std::vector<EnemyIntentSpec>& getEnemyIntents() const
    {
        return currentEnemyIntents_;
    }

    // 界面显示意图用：返回该敌人当前 buff、玩家易伤/姿态和防御条件都计算后的单段伤害。
    int previewEnemyAttackDamage(std::size_t enemyIndex,
                                 const EnemyAction& action) const
    {
        if (enemyIndex >= enemies_.size() ||
            enemies_[enemyIndex].health <= 0) {
            return 0;
        }
        int amount = action.amount;
        if (action.playerBlockThreshold >= 0 &&
            player_.block >= action.playerBlockThreshold) {
            amount = action.alternativeAmount;
        }
        return computeDamage(enemies_[enemyIndex], player_, amount,
                             false, true);
    }

    bool setEnemyIntent(std::size_t index, bool attacking, int damage)
    {
        if (isFinished() || resolving_ || index >= enemies_.size() ||
            enemies_[index].health <= 0 || damage < 0 || damage > 100000) {
            return false;
        }
        EnemyIntentSpec intent;
        intent.name = attacking ? "Test attack" : "Wait";
        if (attacking) {
            EnemyAction action;
            action.kind = EnemyActionKind::Attack;
            action.amount = damage;
            intent.actions.push_back(action);
        }
        currentEnemyIntents_[index] = intent;
        syncEnemyIntentFlags(index);
        resolving_ = true;
        notify(BattleEvent::EnemyChanged);
        resolving_ = false;
        return true;
    }
    PlayCardResult playCardFromHand(
        std::size_t handIndex,
        int targetIndex = -1,
        const CardPile::CardChoice* chimeraChoice = nullptr)
    {
        if (turn_.phase != BattlePhase::PlayerTurn ||
            isFinished() ||
            resolving_) {
            return PlayCardResult::InvalidState;
        }

        const auto& hand = pile_.getHand();

        if (handIndex >= hand.size()) {
            return PlayCardResult::InvalidCard;
        }

        const Card* definition =
            content::findCard(hand[handIndex]);

        if (!definition || !validCard(*definition)) {
            return PlayCardResult::InvalidCard;
        }

        const auto instance = pile_.getHandInstance(handIndex);
        const Card card = resolveCard(*definition, instance);
        const auto effects = effectiveEffects(card);

        if (card.id == "signature_move" && !onlyAttackInHand(handIndex)) {
            return PlayCardResult::InvalidState;
        }

        for (const auto& effect : effects) {
            if (needsSingleTarget(card, effect) &&
                !liveTarget(targetIndex)) {
                return PlayCardResult::InvalidState;
            }
        }

        CardPile::CardChoice selectedChoice{};
        bool hasChoice = false;
        if (card.id == "domain_chimera" && chimeraChoice) {
            const auto choices = getChimeraChoices();
            const auto found = std::find_if(choices.begin(), choices.end(),
                [&](const CardPile::CardChoice& choice) {
                    return choice.source == chimeraChoice->source &&
                        choice.index == chimeraChoice->index &&
                        choice.instance == chimeraChoice->instance &&
                        choice.id == chimeraChoice->id &&
                        choice.instance != instance;
                });
            if (found == choices.end()) return PlayCardResult::InvalidCard;
            selectedChoice = *found;
            hasChoice = true;
        }
        const int xValue = card.isXCost ? (std::max)(0, turn_.energy) : 0;
        const int actualCost = getHandCardCost(handIndex);
        if (turn_.energy < actualCost) {
            return PlayCardResult::NotEnoughEnergy;
        }

        // 所有失败检查完成后才扣费、移牌。
        resolving_ = true;
        turn_.energy -= actualCost;
        pile_.removeFromHand(handIndex);
        if (hasChoice) {
            if (selectedChoice.source == CardPile::PileSource::Hand &&
                selectedChoice.index > handIndex) --selectedChoice.index;
            pile_.moveChoiceToHandFreeThisTurn(selectedChoice);
        }

        // 宿傩的斩击/十影/自动打出等规则统一在这里执行。
        executeCard(card, targetIndex, false, xValue);

        pile_.finishPlayedCard(instance, card.exhaust || card.type == CardType::Power);

        // 卡牌效果、弃牌/消耗处理完成后触发。
        // 失败出牌不会走到这里，也不会增加遗物计数。
        if (player_.health > 0) {
            triggerEnemyCardPlayPassives();
            triggerRelics(
                content::RelicTrigger::CardPlayed,
                &card);
        }

        updateResult();
        if (!isFinished()) refreshEnemyPhases();
        publishState();

        resolving_ = false;
        return PlayCardResult::Success;
    }

    // 旧入口也必须从手牌中找到对应的牌。
    PlayCardResult useCard(const Card& card)
    {
        const auto& hand = pile_.getHand();

        for (std::size_t i = 0; i < hand.size(); ++i) {
            if (hand[i] == card.id) {
                return playCardFromHand(i, 0);
            }
        }

        return PlayCardResult::InvalidCard;
    }

    bool endPlayerTurn()
    {
        if (turn_.phase != BattlePhase::PlayerTurn ||
            resolving_) {
            return false;
        }

        resolving_ = true;

        // 必须在自动弃牌前触发，
        // “手牌为空”才是在检查玩家是否真正打空了手牌。
        triggerRelics(
            content::RelicTrigger::PlayerTurnEnd);

        for (std::size_t i = pile_.getHand().size(); i > 0; --i) {
            const auto index = i - 1;
            const auto* definition = content::findCard(pile_.getHand()[index]);
            if (!definition) {
                pile_.discardFromHand(index);
                continue;
            }

            const auto card = resolveCard(*definition, pile_.getHandInstance(index));
            if (card.ethereal) {
                pile_.exhaustFromHand(index);
            } else if (card.retain) {
                const int currentCost = (std::max)(0,
                    card.cost + pile_.getHandCostDelta(index));
                pile_.reduceHandCost(index,
                    (std::min)(currentCost, card.costReductionOnRetain));
            } else {
                pile_.discardFromHand(index);
            }
        }
        pile_.clearHandFreeThisTurn();

        // 回合结束时触发的宿傩能力（十影固定数值）。
        triggerPlayerTurnEndPowers();
        updateResult();
        if (isFinished()) {
            publishState();
            resolving_ = false;
            return true;
        }
        resetTurnTemporaryState();

        // 神格默认在玩家回合结束时退出；退出姿态本身不再额外给能量。
        if (stance_ == StanceKind::Divinity) {
            stance_ = StanceKind::None;
        }

        // Vault/额外回合：本次结束回合只清理手牌并立即开始新的玩家回合，
        // 不让敌人插入行动。
        if (extraTurnRequested_) {
            extraTurnRequested_ = false;
            ++turn_.round;
            turn_.energy = maxEnergy_;
            turn_.phase = BattlePhase::PlayerTurn;
            beginPlayerTurnEnemyEffects();
            for (std::size_t i = 0; i < relicCounters_.size(); ++i) {
                const auto* relic = content::findRelic(relicIds_[i]);
                if (relic && relic->resetCounterAtPlayerTurnStart) {
                    relicCounters_[i] = 0;
                }
            }
            resetTurnTemporaryState();
            pile_.draw(5, 10);
            triggerPlayerTurnStartPowers();
            publishState();
            resolving_ = false;
            return true;
        }

        turn_.phase = BattlePhase::EnemyTurn;
        publishState();

        resolving_ = false;
        return true;
    }

    bool runEnemyTurn()
    {
        if (turn_.phase != BattlePhase::EnemyTurn || resolving_) return false;
        resolving_ = true;
        const std::size_t enemyCountAtStart = enemies_.size();
        std::vector<EnemyAction> pendingSplits(enemyCountAtStart);
        std::vector<bool> willSplit(enemyCountAtStart, false);
        player_.poison = 0;
        for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
            const auto& actions = currentEnemyIntents_[i].actions;
            const bool splitting = !actions.empty() &&
                actions.front().kind == EnemyActionKind::Split;
            if (!splitting) enemies_[i].poison = 0;
            // 如果护盾撑过了玩家回合，这次临时力量就转为永久力量。
            // 若护盾已被打破，shieldLinkedStrength 会在玩家伤害结算时清零。
            enemies_[i].shieldLinkedStrength = 0;
            enemies_[i].block = 0;

            // 覆甲：敌方回合开始、清空旧格挡之后获得等同层数的格挡。
            if (enemies_[i].health > 0 && enemies_[i].platedArmor > 0) {
                enemies_[i].block = cappedAdd(
                    enemies_[i].block, enemies_[i].platedArmor);
            }

            // 灼烧无视格挡。按 B 已确认口径：伤害 = 灼烧层数 +
            // 当前粉尘层数，然后灼烧层数减一，粉尘不自然衰减。
            if (enemies_[i].health > 0 && enemies_[i].burn > 0) {
                const long long raw = enemies_[i].burn + enemies_[i].dust;
                const int damage = static_cast<int>((std::min)(
                    raw, static_cast<long long>(1000000)));
                enemies_[i].health = (std::max)(0, enemies_[i].health - damage);
                --enemies_[i].burn;
            }
        }

        const int oldPlayerWeak = player_.weak;
        const int oldPlayerVulnerable = player_.vulnerable;
        std::vector<int> oldWeak, oldVulnerable;
        for (const auto& enemy : enemies_) {
            oldWeak.push_back(enemy.weak);
            oldVulnerable.push_back(enemy.vulnerable);
        }

        for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
            auto& enemy = enemies_[i];
if (enemy.health <= 0) continue;

// 敌人本回合开始：先清掉上回合遗留的格挡。
enemy.block = 0;

// 覆甲：清空格挡后，获得等同覆甲层数的格挡。
if (enemy.platedArmor > 0) {
    enemy.block = cappedAdd(enemy.block, enemy.platedArmor);
}

const auto intent = currentEnemyIntents_[i];
            for (const auto& action : intent.actions) {
                int amount = action.amount;
                if (action.playerBlockThreshold >= 0 &&
                    player_.block >= action.playerBlockThreshold) {
                    amount = action.alternativeAmount;
                }
                switch (action.kind) {
                case EnemyActionKind::Attack:
                    for (int hit = 0; hit < action.hits; ++hit) {
                        dealDamage(player_, computeDamage(
                            enemy, player_, amount, false, true));
                        if (player_.health <= 0) break;
                    }
                    break;
                    case EnemyActionKind::DelayApplyStatus:
                    if (action.status == StatusKind::Strength) {
                        enemy.delayedStrength = cappedAdd(enemy.delayedStrength, amount);
                    } else if (action.status == StatusKind::Intangible) {
                        enemy.delayedIntangible = cappedAdd(
                            enemy.delayedIntangible, amount);
                    }
                    break;
                case EnemyActionKind::DelayBlock:
                    enemy.delayedBlock = cappedAdd(enemy.delayedBlock, amount);
                    break;
                case EnemyActionKind::Block:
                    enemy.block = cappedAdd(enemy.block, amount);
                    break;
                case EnemyActionKind::ApplyStatus:
                    if (action.targetPlayer) {
                        applyStatus(player_, action.status, amount);
                    } else if (!action.targetEnemyId.empty()) {
                        const int allyIndex = findLivingEnemyById(
                            action.targetEnemyId, i);
                        if (allyIndex >= 0) {
                            applyStatus(
                                enemies_[static_cast<std::size_t>(allyIndex)],
                                action.status, amount);
                        }
                    } else {
                        applyStatus(enemy, action.status, amount);
                    }
                    break;
                case EnemyActionKind::Split:
                    pendingSplits[i] = action;
                    willSplit[i] = true;
                    break;
                }
                if (player_.health <= 0) break;
            }
            if (player_.health <= 0) break;
        }

        player_.block = 0;

        // 敌方回合结束：覆甲减一；玩家无实体减一并让玩家获得一点力量；
        // 敌方无实体只持续到本次敌方回合结束（例如最终首领第 4 回合）。
        for (auto& enemy : enemies_) {
            if (enemy.health > 0 && enemy.platedArmor > 0) {
                --enemy.platedArmor;
            }
            if (enemy.health > 0 && enemy.intangible > 0) {
                --enemy.intangible;
            }
        }
        if (player_.intangible > 0) {
            --player_.intangible;
            player_.strength = cappedAdd(player_.strength, 1);
        }
        updateResult();
        if (!isFinished()) {
            if (oldPlayerWeak > 0 && player_.weak > 0) --player_.weak;
            if (oldPlayerVulnerable > 0 && player_.vulnerable > 0)
                --player_.vulnerable;
            for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
                if (willSplit[i]) continue;
                if (oldWeak[i] > 0 && enemies_[i].weak > 0) --enemies_[i].weak;
                if (oldVulnerable[i] > 0 && enemies_[i].vulnerable > 0)
                    --enemies_[i].vulnerable;
                planEnemyIntent(i, true);
            }
            for (std::size_t i = 0; i < enemyCountAtStart; ++i) {
                if (willSplit[i]) splitEnemy(i, pendingSplits[i]);
            }
            ++turn_.round;
            turn_.phase = BattlePhase::PlayerTurn;
            turn_.energy = maxEnergy_;
            beginPlayerTurnEnemyEffects();
            for (std::size_t i = 0; i < relicCounters_.size(); ++i) {
                const auto* relic = content::findRelic(relicIds_[i]);
                if (relic && relic->resetCounterAtPlayerTurnStart) {
                    relicCounters_[i] = 0;
                }
            }
            resetTurnTemporaryState();
            pile_.draw(5, 10);
            if (pendingDeath_) {
                player_.health = 0;
                updateResult();
            } else {
                triggerPlayerTurnStartPowers();
            }
        }
        publishState();
        resolving_ = false;
        return true;
    }
    bool writeBackToRun(RunState& run) const
    {
        if (!isFinished() ||
            run.characterId != playerDefinition_.id) {
            return false;
        }

        run.playerHealth = player_.health;
        run.maxEnergy = maxEnergy_;
        run.sukunaFingerCount = sukunaFingerCount_;
        if (run.deckCardIds == permanentDeckIds_) run.deckCardUpgraded = deckUpgraded_;
        return true;
    }

private:
    friend class net::CoopBattle;
    static bool validEnemyDefinition(const EntityDefinition& def)
    {
        if (def.id.empty() || def.maxHealth <= 0 ||
            def.phaseTwoHealthPercent < 0 || def.phaseTwoHealthPercent > 100 ||
            (def.phaseTwoHealthPercent > 0 && def.phaseTwoPattern.empty()) ||
            (!def.switchPatternWhenEnemyDead.empty() && def.phaseTwoPattern.empty())) return false;
        for (const auto* pattern : {&def.pattern, &def.phaseTwoPattern}) {
            for (const auto& intent : *pattern) {
                if (intent.actions.empty() || intent.actions.size() > 20) return false;
                for (const auto& action : intent.actions) {
                    if (action.amount < 0 || action.amount > 100000 ||
                        action.hits < 1 || action.hits > 100 ||
                        action.playerBlockThreshold < -1 ||
                        action.alternativeAmount < 0 ||
                        action.alternativeAmount > 100000) return false;
                    switch (action.kind) {
                    case EnemyActionKind::Attack:
                    case EnemyActionKind::Block:
                    case EnemyActionKind::ApplyStatus:
                    case EnemyActionKind::DelayApplyStatus:
                    case EnemyActionKind::DelayBlock: break;
                    case EnemyActionKind::Split:
                        if (intent.actions.size() != 1 ||
                            action.splitCount != 2 ||
                            action.spawnEnemyId != content::getSmallSlimeDefinition().id) {
                            return false;
                        }
                        break;
                    default: return false;
                    }
                    if (action.kind == EnemyActionKind::ApplyStatus) {
                        // 敌人状态动作只能选择玩家、自己或一名友方敌人，不能同时
                        // 指向玩家和友方，避免配置写错后出现不确定的目标。
                        if (action.targetPlayer && !action.targetEnemyId.empty()) {
                            return false;
                        }
                        switch (action.status) {
                        case StatusKind::Strength: case StatusKind::Dexterity:
                        case StatusKind::Weak: case StatusKind::Vulnerable:
                        case StatusKind::Poison: case StatusKind::Burn:
                        case StatusKind::Dust: case StatusKind::Intangible:
                        case StatusKind::PlatedArmor: break;
                        default: return false;
                        }
                    }
                }
            }
        }
        return true;
    }

    bool shouldEnterPhaseTwo(std::size_t index) const
    {
        if (index >= enemies_.size() || index >= enemyDefinitions_.size()) {
            return false;
        }

        const auto& definition = enemyDefinitions_[index];
        if (!definition.switchPatternWhenEnemyDead.empty() &&
            isEnemyIdDead(definition.switchPatternWhenEnemyDead)) {
            return true;
        }

        if (definition.phaseTwoHealthPercent <= 0 ||
            definition.phaseTwoPattern.empty()) {
            return false;
        }

        return static_cast<long long>(enemies_[index].health) * 100 <=
            static_cast<long long>(definition.maxHealth) *
                definition.phaseTwoHealthPercent;
    }

    void syncEnemyIntentFlags(std::size_t index)
    {
        auto& enemy = enemies_[index];
        enemy.intentAttack = false;
        enemy.attackDamage = 0;
        for (const auto& action : currentEnemyIntents_[index].actions) {
            if (action.kind == EnemyActionKind::Attack) {
                enemy.intentAttack = true;
                enemy.attackDamage = action.amount;
                break;
            }
        }
    }

    void planEnemyIntent(std::size_t index, bool advance)
    {
        if (enemies_[index].health <= 0) {
            currentEnemyIntents_[index] = EnemyIntentSpec{};
            syncEnemyIntentFlags(index);
            return;
        }
        const auto& def = enemyDefinitions_[index];
        // 只有刚进入二阶段的那一刻才将意图位置归零。若已在二阶段，
        // 仍要让 advance 正常推进，否则小啃兽会永远重复第一招。
        if (!enemyPhaseTwo_[index] && shouldEnterPhaseTwo(index)) {
            enemyPhaseTwo_[index] = true;
            enemyPatternPositions_[index] = 0;
        } else if (advance) {
            ++enemyPatternPositions_[index];
        }
        const auto& pattern = enemyPhaseTwo_[index]
            ? def.phaseTwoPattern : def.pattern;
        if (pattern.empty()) {
            EnemyAction action;
            action.amount = 5;
            EnemyIntentSpec fallback;
            fallback.name = "Attack";
            fallback.description = "Base damage: 5";
            fallback.actions.push_back(action);
            currentEnemyIntents_[index] = fallback;
            enemyPatternPositions_[index] = 0;
        } else {
            enemyPatternPositions_[index] %= pattern.size();
            currentEnemyIntents_[index] = pattern[enemyPatternPositions_[index]];
        }
        syncEnemyIntentFlags(index);
    }

    void refreshEnemyPhases()
    {
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            // 死亡敌人没有意图；已进入二阶段的敌人也不能重新归零。
            if (enemies_[i].health <= 0 || enemyPhaseTwo_[i]) {
                continue;
            }

            if (shouldEnterPhaseTwo(i)) {
                planEnemyIntent(i, false);
            }
        }
    }

    static int cappedAdd(int a, int b)
    {
        return static_cast<int>(
            (std::max<long long>)(
                -1000000,
                (std::min<long long>)(
                    1000000,
                    static_cast<long long>(a) + b)));
    }

    void beginPlayerTurnEnemyEffects()
    {
        playerCardsPlayedThisTurn_ = 0;
        enemyDamageTakenThisPlayerTurn_.assign(enemies_.size(), 0);

        // 当前意图中的延迟动作在本回合开始、玩家出牌前生效。
        // round == 1 时不处理，避免战斗开局提前触发珊瑚/机器人效果。
        if (turn_.round > 1) {
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (enemies_[i].health <= 0 || i >= currentEnemyIntents_.size()) {
                    continue;
                }
                auto& actions = currentEnemyIntents_[i].actions;
                int linkedStrength = 0;
                bool gaveLinkedBlock = false;
                for (const auto& action : actions) {
                    if (action.kind == EnemyActionKind::DelayBlock) {
                        enemies_[i].block = cappedAdd(enemies_[i].block, action.amount);
                        gaveLinkedBlock = action.amount > 0;
                    } else if (action.kind == EnemyActionKind::DelayApplyStatus &&
                               action.status == StatusKind::Strength) {
                        enemies_[i].strength = cappedAdd(
                            enemies_[i].strength, action.amount);
                        linkedStrength = action.amount;
                    } else if (action.kind == EnemyActionKind::DelayApplyStatus &&
                               action.status == StatusKind::Intangible) {
                        enemies_[i].intangible = cappedAdd(
                            enemies_[i].intangible, action.amount);
                    }
                }
                if (gaveLinkedBlock && linkedStrength > 0) {
                    enemies_[i].shieldLinkedStrength = linkedStrength;
                }
                actions.erase(std::remove_if(actions.begin(), actions.end(),
                    [](const EnemyAction& action) {
                        return action.kind == EnemyActionKind::DelayBlock ||
                            action.kind == EnemyActionKind::DelayApplyStatus;
                    }), actions.end());
                syncEnemyIntentFlags(i);
            }
        }

        for (auto& enemy : enemies_) {
            if (enemy.health <= 0) continue;
            const int delayedBlock = enemy.delayedBlock;
            const int delayedStrength = enemy.delayedStrength;
            if (enemy.delayedBlock > 0) {
                enemy.block = cappedAdd(enemy.block, enemy.delayedBlock);
                enemy.delayedBlock = 0;
            }
            if (enemy.delayedStrength > 0) {
                enemy.strength = cappedAdd(enemy.strength, enemy.delayedStrength);
                enemy.delayedStrength = 0;
            }
            if (enemy.delayedIntangible > 0) {
                enemy.intangible = cappedAdd(
                    enemy.intangible, enemy.delayedIntangible);
                enemy.delayedIntangible = 0;
            }
            if (delayedBlock > 0 && delayedStrength > 0) {
                enemy.shieldLinkedStrength = delayedStrength;
            }
        }
    }

    void triggerEnemyCardPlayPassives()
    {
        ++playerCardsPlayedThisTurn_;
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (enemies_[i].health <= 0 || i >= enemyDefinitions_.size()) continue;
            const auto& definition = enemyDefinitions_[i];
            if (definition.punishEveryNCards > 0 &&
                definition.punishCardsDamage > 0 &&
                playerCardsPlayedThisTurn_ % definition.punishEveryNCards == 0) {
                dealDamage(player_, definition.punishCardsDamage);
            }
        }
        updateResult();
    }
    void splitEnemy(std::size_t index, const EnemyAction& action)
    {
        if (enemies_[index].health <= 0) {
            return;
        }

        Combatant child = enemies_[index];
        child.block = 0;
        if (index >= rejectWithHandBonus_.size()) {
            rejectWithHandBonus_.resize(index + 1, 0);
        }
        rejectWithHandBonus_[index] = 0;

        auto definition = content::getSmallSlimeDefinition();
        definition.maxHealth = child.health;

        enemies_[index] = child;
        enemyDefinitions_[index] = definition;
        enemyPatternPositions_[index] = 0;
        enemyPhaseTwo_[index] = false;
        planEnemyIntent(index, false);

        for (int n = 1; n < action.splitCount; ++n) {
            enemies_.push_back(child);
            enemyDefinitions_.push_back(definition);
            enemyPatternPositions_.push_back(0);
            enemyPhaseTwo_.push_back(false);
            currentEnemyIntents_.emplace_back();
            rejectWithHandBonus_.push_back(0);
            planEnemyIntent(enemies_.size() - 1, false);
        }
    }
    // 三个时机共用的遗物触发入口。
    void triggerRelics(
        content::RelicTrigger trigger,
        const Card* playedCard = nullptr)
    {
        // 同一次事件统一使用触发前的手牌状态。
        // 避免前一件遗物抽牌后影响后一件遗物的空手判断。
        const bool handWasEmpty =
            pile_.getHand().empty();

        for (std::size_t i = 0; i < relicIds_.size(); ++i) {
            const auto* relic =
                content::findRelic(relicIds_[i]);

            if (!relic || relic->trigger != trigger) {
                continue;
            }

            if (relic->filterCardType) {
                if (!playedCard ||
                    playedCard->type != relic->requiredCardType) {
                    continue;
                }
            }

            if (relic->requireEmptyHand && !handWasEmpty) {
                continue;
            }

            if (relic->requireZeroBlock && player_.block != 0) {
                continue;
            }

            ++relicCounters_[i];

            if (relicCounters_[i] < relic->everyN) {
                continue;
            }

            relicCounters_[i] = 0;

            for (const auto& effect : relic->effects) {
                switch (effect.kind) {
                case content::RelicEffectKind::AddCardToHand:
                    for (int n = 0; n < effect.amount; ++n) {
                        pile_.addCardToHand(effect.cardId);
                    }
                    break;

                case content::RelicEffectKind::GainEnergy:
                    turn_.energy = cappedAdd(
                        turn_.energy, effect.amount);
                    break;

                case content::RelicEffectKind::GainBlock:
                    // 遗物直接给防御，不额外叠加敏捷。
                    player_.block = cappedAdd(
                        player_.block, effect.amount);
                    break;

                case content::RelicEffectKind::Draw:
                    pile_.draw(effect.amount, 10);
                    break;

                case content::RelicEffectKind::ApplyStatus:
                    // 当前遗物状态效果只作用于玩家。
                    if (effect.applyToAllEnemies) {
                        for (auto& enemy : enemies_) {
                            if (enemy.health > 0) {
                                applyStatus(enemy, effect.status, effect.amount);
                            }
                        }
                    } else {
                        applyStatus(player_, effect.status, effect.amount);
                    }
                    break;

                case content::RelicEffectKind::Heal:
                    player_.health = static_cast<int>(
                        (std::min)(
                            static_cast<long long>(
                                playerDefinition_.maxHealth),
                            static_cast<long long>(
                                player_.health) + effect.amount));
                    break;

                case content::RelicEffectKind::DamageAll:
                    for (std::size_t j = 0; j < enemies_.size(); ++j) {
                        if (enemies_[j].health <= 0) continue;
                        auto& enemy = enemies_[j];
                        dealPlayerDamageToEnemy(
                            static_cast<int>(j),
                            computeDamage(
                                player_, enemy, effect.amount,
                                true, false));
                    }
                    break;

                case content::RelicEffectKind::EnterStance:
                    enterStance(effect.stance);
                    break;
                }
            }
        }
    }

    Card resolveCard(const Card& base, CardPile::InstanceId instance) const
    {
        Card card = base;
        if (instance >= deckUpgraded_.size() || !deckUpgraded_[instance]) return card;

        if (base.upgradedCost >= 0) card.cost = base.upgradedCost;
        if (!base.upgradedEffects.empty()) card.effects = base.upgradedEffects;
        card.retain = base.retain || base.upgradedRetain;
        card.ethereal = !base.losesEtherealOnUpgrade &&
            (base.ethereal || base.upgradedEthereal);
        return card;
    }

    void upgradeRandomDeckCard(bool attackOnly = false)
    {
        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < permanentDeckIds_.size(); ++i) {
            if (deckUpgraded_[i]) continue;
            const auto* card = content::findCard(permanentDeckIds_[i]);
            if (card && (card->upgradedCost >= 0 || !card->upgradedEffects.empty() ||
                         card->upgradedRetain || card->upgradedEthereal ||
                         card->losesEtherealOnUpgrade || card->upgradedInnate) &&
                (!attackOnly || card->type == CardType::Attack)) {
                candidates.push_back(i);
            }
        }
        if (candidates.empty()) return;
        std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
        deckUpgraded_[candidates[pick(random_)]] = true;
    }

   static bool validCard(const Card& card)
{
    // -1 约定为 X 费；其他负数都不允许。
    if (card.id.empty() ||
        card.name.empty() ||
        card.cost < -1 ||
        card.cost > 100000 ||
        card.damage < 0 ||
        card.damage > 100000 ||
        card.block < 0 ||
        card.block > 100000) {
        return false;
    }

    // 普通旧卡：没有 effects 时，必须至少有伤害或格挡。
    if (card.effects.empty()) {
        return card.damage > 0 || card.block > 0;
    }

    if (card.effects.size() > 100) {
        return false;
    }

    for (const auto& effect : card.effects) {
        if (effect.amount < 0 ||
            effect.amount > 100000 ||
            effect.times < 1 ||
            effect.times > 100 ||
            effect.statusStacks < 0 ||
            effect.statusStacks > 100000) {
            return false;
        }

        // 只有“造成伤害、全体伤害、施加状态”允许指定敌人目标。
        // Heal、LoseHealth、DelayEnergy、DelayDraw 都是玩家自身效果，
        // 因此只允许 None 或 Self。
        switch (effect.kind) {
        case EffectKind::Damage:
        case EffectKind::DamageAll:
        case EffectKind::ApplyStatus:
        case EffectKind::RejectWithHand:
            break;

        case EffectKind::Block:
        case EffectKind::Draw:
        case EffectKind::GainEnergy:
        case EffectKind::EnterStance:
        case EffectKind::ExitStance:
        case EffectKind::GainMantra:
        case EffectKind::DamageThenBlockEqual:
        case EffectKind::DamageWithMantra:
        case EffectKind::ExtraTurn:
        case EffectKind::QueueDeath:
        case EffectKind::AddPower:
        case EffectKind::Heal:
        case EffectKind::LoseHealth:
        case EffectKind::DelayEnergy:
        case EffectKind::DelayDraw:
        case EffectKind::BoostNextSlash:
        case EffectKind::BoostNextAttack:
        case EffectKind::ApplyBurn:
        case EffectKind::ApplyDust:
        case EffectKind::DetonateDust:
        case EffectKind::DetonateBurnAndDust:
            if (effect.target != CardTarget::None &&
                effect.target != CardTarget::Self) {
                return false;
            }
            break;
        }
    }

    return true;
}

    static std::vector<EffectSpec> effectiveEffects(
        const Card& card)
    {
        if (!card.effects.empty()) {
            return card.effects;
        }

        std::vector<EffectSpec> effects;

        if (card.damage > 0) {
            EffectSpec effect;
            effect.kind = EffectKind::Damage;
            effect.amount = card.damage;
            effect.target = CardTarget::SingleEnemy;
            effects.push_back(effect);
        }

        if (card.block > 0) {
            EffectSpec effect;
            effect.kind = EffectKind::Block;
            effect.amount = card.block;
            effect.target = CardTarget::Self;
            effects.push_back(effect);
        }

        return effects;
    }

    static CardTarget effectTarget(
        const Card& card,
        const EffectSpec& effect)
    {
        if (effect.kind == EffectKind::DamageAll) {
            return CardTarget::AllEnemies;
        }

        return effect.target == CardTarget::None
            ? card.target
            : effect.target;
    }

    static bool needsSingleTarget(
        const Card& card,
        const EffectSpec& effect)
    {
       return effectTarget(card, effect) == CardTarget::SingleEnemy ||
       effect.condition == EffectCondition::TargetIntentAttack ||
       effect.condition == EffectCondition::TargetIntentNotAttack ||
       effect.condition == EffectCondition::TargetHealthAtLeastPercent;
    }

    bool onlyAttackInHand(std::size_t handIndex) const
    {
        const auto& hand = pile_.getHand();
        for (std::size_t i = 0; i < hand.size(); ++i) {
            if (i == handIndex) continue;
            const Card* definition = content::findCard(hand[i]);
            if (definition && definition->type == CardType::Attack) {
                return false;
            }
        }
        return true;
    }

    bool liveTarget(int index) const
    {
        return index >= 0 &&
               static_cast<std::size_t>(index) < enemies_.size() &&
               enemies_[index].health > 0;
               
    }

    int findLivingEnemyById(const std::string& id,
                            std::size_t excludedIndex) const
    {
        if (id.empty()) return -1;

        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (i == excludedIndex || enemies_[i].health <= 0) continue;
            if (i < enemyDefinitions_.size() &&
                enemyDefinitions_[i].id == id) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    bool isEnemyIdDead(const std::string& id) const
    {
        if (id.empty()) return false;

        for (std::size_t i = 0; i < enemyDefinitions_.size(); ++i) {
            if (enemyDefinitions_[i].id == id) {
                return i < enemies_.size() && enemies_[i].health <= 0;
            }
        }
        return false;
    }
    int livingEnemyCount() const
    {
        int count = 0;

        for (const auto& enemy : enemies_) {
            if (enemy.health > 0) ++count;
        }

        return count;
    }

    bool conditionMatches(
        const EffectSpec& effect,
        int target,
        bool startedCalm) const
    {
        switch (effect.condition) {
        case EffectCondition::None:
            return true;

        case EffectCondition::InStanceCalm:
            return startedCalm;
        case EffectCondition::InStanceWrath:
            return stance_ == StanceKind::Wrath;
        case EffectCondition::NotInStanceWrath:
            return stance_ != StanceKind::Wrath;

        case EffectCondition::TargetIntentAttack:
            return target >= 0 &&
                   static_cast<std::size_t>(target) <
                       enemies_.size() &&
                   enemies_[target].intentAttack;

        case EffectCondition::TargetIntentNotAttack:
            return target >= 0 &&
                   static_cast<std::size_t>(target) <
                       enemies_.size() &&
                   !enemies_[target].intentAttack;
        case EffectCondition::TargetHealthAtLeastPercent: {
            if (!liveTarget(target) ||
                static_cast<std::size_t>(target) >= enemyDefinitions_.size()) {
                return false;
            }
            const int percent = effect.healthPercent > 0
                ? effect.healthPercent
                : effect.conditionPercent;
            if (percent < 0 || percent > 100) {
                return false;
            }
            return static_cast<long long>(enemies_[target].health) * 100 >=
                static_cast<long long>(enemyDefinitions_[target].maxHealth) *
                    percent;
        }
        }

        return false;
    }

    int computeDamage(
        const Combatant& source,
        const Combatant& target,
        int base,
        bool sourceIsPlayer,
        bool targetIsPlayer) const
    {
        double amount = (std::max)(
            0.0,
            static_cast<double>(base) + source.strength);

        if (source.weak > 0) amount *= 0.75;
        if (target.vulnerable > 0) amount *= 1.5;

        if (sourceIsPlayer &&
            stance_ == StanceKind::Wrath) {
            amount *= 2;
        }
        if (sourceIsPlayer &&
            stance_ == StanceKind::Divinity) {
            amount *= 3;
        }

        if (targetIsPlayer &&
            stance_ == StanceKind::Wrath) {
            amount *= 2;
        }

        return static_cast<int>(
            (std::min)(1000000.0, std::floor(amount)));
    }

    static void dealDamage(
        Combatant& target,
        int amount,
        bool ignoreBlock = false)
    {
        int remainingDamage = (std::max)(0, amount);
        if (!ignoreBlock) {
            const int absorbed =
                (std::min)(target.block, remainingDamage);
            target.block -= absorbed;
            remainingDamage -= absorbed;
        }
        if (target.intangible > 0 && remainingDamage > 0) remainingDamage = 1;
        target.health = (std::max)(
            0,
            target.health - remainingDamage);
    }

    void dealDamageToEnemy(
        std::size_t index,
        int amount,
        bool ignoreBlock = false)
    {
        if (index >= enemies_.size() || amount <= 0) return;
        auto& target = enemies_[index];
        if (index < enemyDefinitions_.size()) {
            const int cap = enemyDefinitions_[index].maxDamagePerPlayerTurn;
            if (cap > 0 && index < enemyDamageTakenThisPlayerTurn_.size()) {
                const int allowed = (std::max)(
                    0, cap - enemyDamageTakenThisPlayerTurn_[index]);
                if (allowed <= 0) return;
                const int absorbed = ignoreBlock
                    ? 0 : (std::min)(target.block, amount);
                if (!ignoreBlock) target.block -= absorbed;
                int lifeDamage = (std::min)(amount - absorbed, allowed);
                if (target.intangible > 0 && lifeDamage > 0) {
                    lifeDamage = 1;
                }
                target.health = (std::max)(0, target.health - lifeDamage);
                enemyDamageTakenThisPlayerTurn_[index] += lifeDamage;
                if (target.block == 0 && target.shieldLinkedStrength > 0) {
                    target.strength = cappedAdd(
                        target.strength, -target.shieldLinkedStrength);
                    target.shieldLinkedStrength = 0;
                }
                return;
            }
        }
        const int before = target.health;
        dealDamage(target, amount, ignoreBlock);
        if (index < enemyDamageTakenThisPlayerTurn_.size()) {
            enemyDamageTakenThisPlayerTurn_[index] +=
                (std::max)(0, before - target.health);
        }
        if (target.block == 0 && target.shieldLinkedStrength > 0) {
            target.strength = cappedAdd(
                target.strength, -target.shieldLinkedStrength);
            target.shieldLinkedStrength = 0;
        }
    }

    void applyStatus(
        Combatant& target,
        StatusKind status,
        int stacks,
        bool fromPlayer = false)
    {
        const bool negative =
            status == StatusKind::Vulnerable ||
            status == StatusKind::Weak ||
            status == StatusKind::Poison;
        if (negative && stacks > 0 && target.artifact > 0) {
            --target.artifact;
            return;
        }
        if (fromPlayer && stacks > 0 &&
            (status == StatusKind::Burn || status == StatusKind::Dust)) {
            stacks = cappedAdd(stacks, powerValueSum("kindle"));
        }
        switch (status) {
        case StatusKind::Vulnerable:
            target.vulnerable =
                cappedAdd(target.vulnerable, stacks);
            break;

        case StatusKind::Weak:
            target.weak =
                cappedAdd(target.weak, stacks);
            break;

        case StatusKind::Strength:
            target.strength =
                cappedAdd(target.strength, stacks);
            break;

        case StatusKind::Dexterity:
            target.dexterity =
                cappedAdd(target.dexterity, stacks);
            break;

        case StatusKind::Poison:
            target.poison =
                cappedAdd(target.poison, stacks);
            break;

        case StatusKind::Burn:
            target.burn = (std::min)(
                1000000LL,
                target.burn + (std::max)(0, stacks));
            break;

        case StatusKind::Dust:
            target.dust = (std::min)(
                1000000LL,
                target.dust + (std::max)(0, stacks));
            break;

        case StatusKind::Intangible:
            target.intangible = cappedAdd(target.intangible, stacks);
            break;

        case StatusKind::PlatedArmor:
            target.platedArmor = cappedAdd(target.platedArmor, stacks);
            break;
        }
    }

    void exitStance()
    {
        const StanceKind previous = stance_;
        if (previous == StanceKind::Calm) {
            turn_.energy = cappedAdd(turn_.energy, 2);
        }

        stance_ = StanceKind::None;
        if (previous != StanceKind::None) {
            triggerMentalFortress();
        }
    }

    void enterStance(StanceKind stance)
    {
        const StanceKind previous = stance_;
        if (stance == previous) {
            // 同姿态重进不算一次转换；保留原本退出平静给能量的行为。
            if (previous == StanceKind::Calm) {
                turn_.energy = cappedAdd(turn_.energy, 2);
            }
            if (stance == StanceKind::Divinity) {
                turn_.energy = cappedAdd(turn_.energy, 3);
            }
            return;
        }

        if (previous == StanceKind::Calm) {
            turn_.energy = cappedAdd(turn_.energy, 2);
        }
        stance_ = stance;
        if (stance == StanceKind::Divinity) {
            turn_.energy = cappedAdd(turn_.energy, 3);
        }
        triggerMentalFortress();
        if (stance == StanceKind::Wrath) {
            triggerMilkDescend();
        }
    }

    std::vector<int> chooseTargets(
        CardTarget target,
        int selected)
    {
        std::vector<int> targets;

        if (target == CardTarget::SingleEnemy) {
            if (liveTarget(selected)) {
                targets.push_back(selected);
            }

            return targets;
        }

        if (target == CardTarget::AllEnemies ||
            target == CardTarget::RandomEnemy) {
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (enemies_[i].health > 0) {
                    targets.push_back(static_cast<int>(i));
                }
            }

            if (target == CardTarget::RandomEnemy &&
                !targets.empty()) {
                std::uniform_int_distribution<std::size_t>
                    pick(0, targets.size() - 1);

                const int chosen = targets[pick(random_)];
                targets.assign(1, chosen);
            }
        }

        return targets;
    }

    int powerCount(const std::string& id) const
    {
        return static_cast<int>(
            std::count(powers_.begin(), powers_.end(), id));
    }

    int powerValueSum(const std::string& id) const
    {
        int sum = 0;
        for (std::size_t i = 0; i < powers_.size(); ++i) {
            if (powers_[i] == id) {
                sum = cappedAdd(sum, powerValues_[i]);
            }
        }
        return sum;
    }

    int randomLiveEnemy()
    {
        std::vector<int> alive;
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (enemies_[i].health > 0) {
                alive.push_back(static_cast<int>(i));
            }
        }
        if (alive.empty()) return -1;
        std::uniform_int_distribution<std::size_t> pick(0, alive.size() - 1);
        return alive[pick(random_)];
    }

    int scaleTenShadowsValue(const Card& card, int value) const
    {
        if (!hasTag(card, "ten_shadows") ||
            powerCount("domain_chimera") <= 0) {
            return value;
        }
        return static_cast<int>(std::floor(
            static_cast<double>(value) * 1.5));
    }

    int applyActiveSlashMultiplier(int damage) const
    {
        if (activeSlashDamageMultiplier_ == 1.0) return damage;
        return static_cast<int>(std::floor(
            static_cast<double>(damage) * activeSlashDamageMultiplier_));
    }

    void applyDustForSlashHit(const Card& card, int enemyIndex)
    {
        if (!hasTag(card, "slash")) return;
        const int dust = powerValueSum("vow_furnace");
        if (dust <= 0 || !liveTarget(enemyIndex)) return;
        applyStatus(enemies_[enemyIndex], StatusKind::Dust, dust, true);
    }

    void triggerMentalFortress()
    {
        const int bonus = powerValueSum("mental_fortress");
        if (bonus <= 0) return;
        player_.block = cappedAdd(player_.block,
            (std::max)(0, cappedAdd(bonus, player_.dexterity)));
    }

    void triggerMilkDescend()
    {
        const int drawCount = powerValueSum("milk_descend");
        if (drawCount > 0) pile_.draw(drawCount, 10);
    }

    void triggerRejectWithHand(int enemyIndex)
    {
        if (enemyIndex < 0 ||
            static_cast<std::size_t>(enemyIndex) >= rejectWithHandBonus_.size()) {
            return;
        }
        const int bonus = rejectWithHandBonus_[enemyIndex];
        if (bonus <= 0) return;
        player_.block = cappedAdd(player_.block,
            (std::max)(0, cappedAdd(bonus, player_.dexterity)));
        if (enemies_[enemyIndex].health <= 0) {
            rejectWithHandBonus_[enemyIndex] = 0;
        }
    }

    void dealPlayerDamageToEnemy(
        int enemyIndex,
        int amount,
        bool ignoreBlock = false)
    {
        if (!liveTarget(enemyIndex)) return;
        dealDamageToEnemy(
            static_cast<std::size_t>(enemyIndex), amount, ignoreBlock);
        triggerRejectWithHand(enemyIndex);
    }

    void applyCardDamageToEnemy(
        const Card& card,
        const EffectSpec& effect,
        int enemyIndex)
    {
        if (!liveTarget(enemyIndex)) return;
        auto& enemy = enemies_[enemyIndex];
        const int baseAmount = (std::max)(0,
            scaleTenShadowsValue(card, effect.amount) +
            activeAttackDamageBonus_);
        int damage = computeDamage(player_, enemy, baseAmount, true, false);
        damage = applyActiveSlashMultiplier(damage);
        dealPlayerDamageToEnemy(enemyIndex, damage, effect.ignoreBlock);
        applyDustForSlashHit(card, enemyIndex);
    }

    void resetTurnTemporaryState()
    {
        slashPlayedThisTurn_ = 0;
        nextSlashBoost_ = false;
        rejectWithHandBonus_.assign(enemies_.size(), 0);
    }

    void triggerPlayerTurnEndPowers()
    {
        for (std::size_t i = 0; i < powers_.size(); ++i) {
            if (i >= powerValues_.size() || i >= powerCounters_.size()) break;
            const std::string& id = powers_[i];
            if (id == "ten_dogs") {
                const int damage = (std::max)(0, powerValues_[i]);
                for (int hit = 0; hit < 2; ++hit) {
                    const int target = randomLiveEnemy();
                    if (target < 0) break;
                    dealPlayerDamageToEnemy(target, damage);
                }
            } else if (id == "ten_elephant") {
                player_.block = cappedAdd(
                    player_.block,
                    (std::max)(0, powerValues_[i]));
            } else if (id == "ten_nue") {
                const int damage = (std::max)(0, powerValues_[i]);
                for (std::size_t j = 0; j < enemies_.size(); ++j) {
                    if (enemies_[j].health <= 0) continue;
                    dealPlayerDamageToEnemy(static_cast<int>(j), damage);
                }
                ++powerCounters_[i];
                if (powerCounters_[i] % 2 == 0) {
                    for (auto& enemy : enemies_) {
                        if (enemy.health <= 0) continue;
                        applyStatus(enemy, StatusKind::Vulnerable, 1);
                    }
                }
            }
        }
    }

    void executeCard(
        const Card& card,
        int selectedTarget,
        bool isAutoPlay,
        int xValue = 0)
    {
        const bool isSlash = hasTag(card, "slash");
        const int priorSlashCount = slashPlayedThisTurn_;
        if (isSlash) ++slashPlayedThisTurn_;
        if (card.id == "mahoraga") mahoragaPlayedThisBattle_ = true;

        const double previousMultiplier = activeSlashDamageMultiplier_;
        if (isSlash && nextSlashBoost_) {
            nextSlashBoost_ = false;
            activeSlashDamageMultiplier_ = previousMultiplier * 1.5;
        }

        const bool isAttackCard = card.type == CardType::Attack;
        const int consumedAttackBonus = isAttackCard ? nextAttackBonus_ : 0;
        if (isAttackCard) nextAttackBonus_ = 0;
        const int previousAttackBonus = activeAttackDamageBonus_;
        activeAttackDamageBonus_ = consumedAttackBonus;

        int executions = 1;
        if (isSlash) executions += powerCount("vow_slash");
        if (card.id == "kai_combo" && priorSlashCount > 0) {
            ++executions;
        }

        const bool startedCalm = stance_ == StanceKind::Calm;
        const auto effects = effectiveEffects(card);

        for (int execution = 0; execution < executions; ++execution) {
            for (const auto& rawEffect : effects) {
                if (player_.health <= 0) break;

                EffectSpec effect = rawEffect;
                if (card.isXCost &&
                    (effect.xMultiplier != 0 || effect.xOffset != 0)) {
                    const auto scaled = [xValue](int multiplier, int offset) {
                        const long long value =
                            static_cast<long long>(multiplier) * xValue + offset;
                        return static_cast<int>((std::max)(0LL,
                            (std::min)(1000000LL, value)));
                    };
                    if (effect.kind == EffectKind::ApplyStatus) {
                        effect.statusStacks = scaled(
                            effect.xMultiplier, effect.xOffset);
                    } else {
                        effect.amount = scaled(
                            effect.xMultiplier, effect.xOffset);
                    }
                }

                if (!conditionMatches(effect, selectedTarget, startedCalm)) {
                    continue;
                }

                const int repeats =
                    effect.repeat == RepeatMode::Times
                        ? effect.times
                        : effect.repeat == RepeatMode::PerEnemy
                            ? livingEnemyCount()
                            : 1;

                for (int i = 0; i < repeats; ++i) {
                    const bool mayUpgrade = card.id == "lesson_learned" &&
                        effect.kind == EffectKind::Damage &&
                        liveTarget(selectedTarget);
                    applyEffect(card, effect, selectedTarget);
                    if (mayUpgrade && !liveTarget(selectedTarget)) {
                        upgradeRandomDeckCard();
                    }
                }
            }
            if (player_.health <= 0) break;
        }

        // 伏魔御厨子：手动打出的斩击牌自动带出一张解·斩；
        // 自动打出的斩击牌不再触发，避免递归。
        const int shrineCount = powerCount("domain_shrine");
        if (!isAutoPlay && isSlash && shrineCount > 0 &&
            player_.health > 0 && livingEnemyCount() > 0) {
            activeSlashDamageMultiplier_ = previousMultiplier;
            activeAttackDamageBonus_ = previousAttackBonus;
            const Card* generated = content::findCard("kai_slash");
            if (generated) {
                for (int i = 0; i < shrineCount; ++i) {
                    if (livingEnemyCount() == 0 || player_.health <= 0) break;
                    const int autoTarget = liveTarget(selectedTarget)
                        ? selectedTarget
                        : randomLiveEnemy();
                    executeCard(*generated, autoTarget, true);
                }
            }
        }

        // 伏魔御厨子：打出的瞬间自动打出 2 次解和 2 次捌。
        if (!isAutoPlay && card.id == "domain_shrine" &&
            player_.health > 0 && livingEnemyCount() > 0) {
            activeSlashDamageMultiplier_ = previousMultiplier;
            activeAttackDamageBonus_ = previousAttackBonus;
            const char* autoCards[4] = {"kai", "hachi", "kai", "hachi"};
            for (const char* id : autoCards) {
                if (livingEnemyCount() == 0 || player_.health <= 0) break;
                const Card* autoCard = content::findCard(id);
                if (!autoCard) continue;
                const int autoTarget = liveTarget(selectedTarget)
                    ? selectedTarget
                    : randomLiveEnemy();
                executeCard(*autoCard, autoTarget, true);
            }
        }

        // 自动打出的牌同样触发遗物（能量不消耗、不进弃牌堆）。
        if (isAutoPlay && player_.health > 0) {
            triggerRelics(content::RelicTrigger::CardPlayed, &card);
        }

        activeSlashDamageMultiplier_ = previousMultiplier;
        activeAttackDamageBonus_ = previousAttackBonus;
    }

    void applyEffect(
        const Card& card,
        const EffectSpec& effect,
        int selected)
    {
        switch (effect.kind) {
        case EffectKind::Block: {
            const int baseAmount = scaleTenShadowsValue(card,
                (std::max)(0, effect.amount));
            player_.block = cappedAdd(
                player_.block,
                (std::max)(
                    0,
                    cappedAdd(
                        baseAmount,
                        player_.dexterity)));
            return;
        }

        case EffectKind::Draw:
            pile_.draw(effect.amount, 10);
            return;

        case EffectKind::GainEnergy:
            turn_.energy =
                cappedAdd(turn_.energy, effect.amount);
            return;

        case EffectKind::EnterStance:
            enterStance(effect.stance);
            return;

        case EffectKind::ExitStance:
            exitStance();
            return;
        case EffectKind::GainMantra:
            gainMantra(effect.amount);
            return;
        case EffectKind::QueueDeath:
            pendingDeath_ = true;
            return;
        case EffectKind::ExtraTurn:
            extraTurnRequested_ = true;
            return;
        case EffectKind::AddPower: {
            const int value = card.id == "dragon_form"
                ? 0
                : scaleTenShadowsValue(card, effect.amount);
            powers_.push_back(card.id);
            powerValues_.push_back(value);
            powerCounters_.push_back(0);
            if (card.id == "vow_slash") {
                player_.strength = cappedAdd(player_.strength, -1);
            }
            return;
        }
        case EffectKind::DamageThenBlockEqual: {
            const auto targets = chooseTargets(effectTarget(card, effect), selected);
            for (int index : targets) {
                auto& enemy = enemies_[index];
                const int before = enemy.health;
                const int baseAmount = (std::max)(0,
                    scaleTenShadowsValue(card, effect.amount) +
                    activeAttackDamageBonus_);
                int damage = computeDamage(
                    player_, enemy, baseAmount, true, false);
                damage = applyActiveSlashMultiplier(damage);
                dealPlayerDamageToEnemy(index, damage, effect.ignoreBlock);
                player_.block = cappedAdd(player_.block,
                    (std::max)(0, before - enemy.health));
                applyDustForSlashHit(card, index);
            }
            return;
        }
        case EffectKind::DamageWithMantra: {
            EffectSpec damage = effect;
            damage.kind = EffectKind::Damage;
            damage.amount = cappedAdd(effect.amount, totalMantraGained_);
            applyEffect(card, damage, selected);
            return;
        }
        case EffectKind::Heal:
            player_.health = (std::min)(
                playerDefinition_.maxHealth,
                player_.health + (std::max)(0, effect.amount));
            return;
        case EffectKind::LoseHealth:
            player_.health = (std::max)(
                0, player_.health - (std::max)(0, effect.amount));
            return;
        case EffectKind::DelayEnergy:
            delayedEnergyNextTurn_ = cappedAdd(
                delayedEnergyNextTurn_, (std::max)(0, effect.amount));
            return;
        case EffectKind::DelayDraw:
            delayedDrawNextTurn_ = cappedAdd(
                delayedDrawNextTurn_, (std::max)(0, effect.amount));
            return;
        case EffectKind::ApplyBurn:
        case EffectKind::ApplyDust: {
            EffectSpec status = effect;
            status.kind = EffectKind::ApplyStatus;
            status.status = effect.kind == EffectKind::ApplyBurn
                ? StatusKind::Burn : StatusKind::Dust;
            status.statusStacks = effect.amount;
            applyEffect(card, status, selected);
            return;
        }
        case EffectKind::DetonateDust:
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                auto& enemy = enemies_[i];
                if (enemy.health <= 0) continue;
                const int stacks = static_cast<int>((std::min)(enemy.dust, 500000LL));
                int damage = computeDamage(player_, enemy, stacks * 2, true, false);
                damage = applyActiveSlashMultiplier(damage);
                dealPlayerDamageToEnemy(static_cast<int>(i), damage);
                enemy.burn = (std::min)(1000000LL, enemy.burn + enemy.dust);
                enemy.dust = 0;
            }
            return;
        case EffectKind::DetonateBurnAndDust:
            for (int index : chooseTargets(effectTarget(card, effect), selected)) {
                auto& enemy = enemies_[index];
                const int burn = static_cast<int>((std::min)(enemy.burn, 1000000LL));
                const int dust = static_cast<int>((std::min)(enemy.dust, 500000LL));
                int damage = computeDamage(player_, enemy, burn + dust * 2, true, false);
                damage = applyActiveSlashMultiplier(damage);
                dealPlayerDamageToEnemy(index, damage);
                enemy.burn = 0;
                enemy.dust = 0;
            }
            return;
        case EffectKind::BoostNextSlash:
            nextSlashBoost_ = true;
            return;
        case EffectKind::RejectWithHand:
            for (int index : chooseTargets(effectTarget(card, effect), selected)) {
                if (index < 0 ||
                    static_cast<std::size_t>(index) >= rejectWithHandBonus_.size()) {
                    continue;
                }
                rejectWithHandBonus_[index] = cappedAdd(
                    rejectWithHandBonus_[index],
                    (std::max)(0, effect.amount));
            }
            return;
        case EffectKind::BoostNextAttack:
            nextAttackBonus_ = cappedAdd(
                nextAttackBonus_, (std::max)(0, effect.amount));
            return;
        default:
            break;
        }

        const CardTarget target =
            effectTarget(card, effect);

        if (target == CardTarget::Self) {
            if (effect.kind == EffectKind::ApplyStatus) {
                applyStatus(
                    player_,
                    effect.status,
                    effect.statusStacks);
            } else if (effect.kind == EffectKind::Damage) {
                const int scaledAmount = scaleTenShadowsValue(card, effect.amount);
                dealDamage(
                    player_,
                    computeDamage(
                        player_,
                        player_,
                        scaledAmount,
                        true,
                        true),
                    effect.ignoreBlock);
            }

            return;
        }

        for (int index : chooseTargets(target, selected)) {
            if (effect.kind == EffectKind::ApplyStatus) {
                applyStatus(
                    enemies_[index],
                    effect.status,
                    effect.statusStacks,
                    true);
            } else if (
                effect.kind == EffectKind::Damage ||
                effect.kind == EffectKind::DamageAll) {
                applyCardDamageToEnemy(card, effect, index);
            }
        }
    }

    void triggerPlayerTurnStartPowers()
    {
        if (delayedEnergyNextTurn_ > 0) {
            turn_.energy = cappedAdd(turn_.energy, delayedEnergyNextTurn_);
            delayedEnergyNextTurn_ = 0;
        }
        if (delayedDrawNextTurn_ > 0) {
            const int drawCount = delayedDrawNextTurn_;
            delayedDrawNextTurn_ = 0;
            pile_.draw(drawCount, 10);
        }
        for (std::size_t i = 0; i < powers_.size(); ++i) {
            if (powers_[i] == "dragon_form") {
                powerValues_[i] = cappedAdd(powerValues_[i], 1);
                turn_.energy = cappedAdd(turn_.energy, powerValues_[i]);
            } else if (powers_[i] == "devotion") {
                gainMantra(powerValues_[i]);
            }
        }
    }

    static void decayDurations(Combatant& entity)
    {
        if (entity.weak > 0) --entity.weak;
        if (entity.vulnerable > 0) --entity.vulnerable;
    }

    bool hasRelic(const std::string& id) const
    {
        return std::find(relicIds_.begin(), relicIds_.end(), id) != relicIds_.end();
    }

    void applySukunaFingerRewards()
    {
        if (sukunaRewardsProcessed_ || !hasRelic("sukuna_finger")) return;
        sukunaRewardsProcessed_ = true;

        const int oldCount = sukunaFingerCount_;
        // 按“每场战斗”计数：普通战 +1、精英战 +2、Boss 战 +3。
        // 同一场出现多只敌人（如两只小啃兽、大史莱姆分裂）不重复计数。
        int gained = 1;
        for (const auto& definition : enemyDefinitions_) {
            if (definition.rank == EnemyRank::Boss) {
                gained = 3;
                break;
            }
            if (definition.rank == EnemyRank::Elite) {
                gained = 2;
            }
        }
        sukunaFingerCount_ = cappedAdd(sukunaFingerCount_, gained);

        const int upgrades = sukunaFingerCount_ / 3 - oldCount / 3;
        for (int i = 0; i < upgrades; ++i) {
            upgradeRandomDeckCard(true);
        }
        if (sukunaFingerCount_ >= 5) {
            player_.health = (std::min)(
                playerDefinition_.maxHealth, player_.health + 3);
        }
        if (sukunaFingerCount_ >= 10) {
            maxEnergy_ = (std::max)(maxEnergy_, 4);
        }
    }

    void updateResult()
    {
        if (player_.health <= 0) {
            result_ = BattleResult::PlayerLost;
        } else if (livingEnemyCount() == 0) {
            applySukunaFingerRewards();
            result_ = BattleResult::PlayerWon;
        }

        if (result_ != BattleResult::None) {
            turn_.phase = BattlePhase::Finished;
        }
    }

    void notify(BattleEvent event)
    {
        if (observer_) {
            observer_->onBattleChanged(event);
        }
    }

    void publishState()
    {
        notify(BattleEvent::HandChanged);
        notify(BattleEvent::PlayerChanged);
        notify(BattleEvent::EnemyChanged);
        notify(BattleEvent::TurnChanged);

        if (isFinished()) {
            notify(BattleEvent::BattleFinished);
        }
    }

    EntityDefinition playerDefinition_;
    std::vector<EntityDefinition> enemyDefinitions_;
    std::vector<std::size_t> enemyPatternPositions_;
    std::vector<bool> enemyPhaseTwo_;
    std::vector<EnemyIntentSpec> currentEnemyIntents_;
    std::vector<int> enemyDamageTakenThisPlayerTurn_;

    Combatant player_;
    std::vector<Combatant> enemies_;

    TurnState turn_;
    CardPile pile_;
    int maxEnergy_ = 3;
    int delayedEnergyNextTurn_ = 0;
    int delayedDrawNextTurn_ = 0;
    StanceKind stance_ = StanceKind::None;
    BattleResult result_ = BattleResult::None;

    std::vector<std::string> relicIds_;
    std::vector<int> relicCounters_;
    int mantra_ = 0;
    int totalMantraGained_ = 0;
    bool pendingDeath_ = false;
    std::vector<std::string> powers_;
    std::vector<int> powerValues_;
    std::vector<int> powerCounters_;
    int slashPlayedThisTurn_ = 0;
    bool nextSlashBoost_ = false;
    bool mahoragaPlayedThisBattle_ = false;
    double activeSlashDamageMultiplier_ = 1.0;
    int nextAttackBonus_ = 0;
    int activeAttackDamageBonus_ = 0;
    std::vector<int> rejectWithHandBonus_;
    std::vector<std::string> permanentDeckIds_;
    std::vector<bool> deckUpgraded_;

    std::mt19937 random_{};

    BattleObserver* observer_ = nullptr;
    bool resolving_ = false;
    bool extraTurnRequested_ = false;
    int playerCardsPlayedThisTurn_ = 0;
    int sukunaFingerCount_ = 0;
    int sukunaBattleStartCount_ = 0;
    bool sukunaRewardsProcessed_ = false;
};

} // namespace battle
