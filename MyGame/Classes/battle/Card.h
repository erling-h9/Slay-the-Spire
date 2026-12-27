#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace battle {

enum class CardType {
    Attack,
    Skill,
    Power
};

enum class CardTarget {
    None,
    Self,
    SingleEnemy,
    AllEnemies,
    RandomEnemy
};

enum class CardRarity {
    Starter,
    Common,
    Uncommon,
    Rare
};

enum class StanceKind {
    None,
    Calm,
    Wrath,
    Divinity
};

enum class StatusKind {
    Vulnerable,
    Weak,
    Strength,
    Dexterity,
    Poison,
    Burn,
    Dust,
    Intangible,
    PlatedArmor
};

enum class EffectKind {
    Damage,
    DamageAll,
    Block,
    Draw,
    GainEnergy,
    ApplyStatus,
    EnterStance,
    ExitStance,
    GainMantra,
    DamageThenBlockEqual,
    DamageWithMantra,
    ExtraTurn,
    QueueDeath,
    AddPower,
    Heal,
    LoseHealth,
    DetonateDust,
    DetonateBurnAndDust,
    DelayEnergy,
    DelayDraw,
    BoostNextSlash,
    ApplyBurn,
    ApplyDust,
    RejectWithHand,
    BoostNextAttack
};

enum class EffectCondition {
    None,
    TargetIntentAttack,
    TargetIntentNotAttack,
    InStanceCalm,
    InStanceWrath,
    NotInStanceWrath,
    TargetHealthAtLeastPercent
};

enum class RepeatMode {
    Once,
    Times,
    PerEnemy
};

struct EffectSpec {
    EffectKind kind = EffectKind::Damage;

    int amount = 0;

    // Times 时使用，必须大于 0。
    int times = 1;

    StatusKind status = StatusKind::Vulnerable;
    int statusStacks = 0;

    StanceKind stance = StanceKind::None;
    EffectCondition condition = EffectCondition::None;
    int conditionPercent = 50;
    RepeatMode repeat = RepeatMode::Once;

    // None 表示沿用整张牌的默认目标。
    CardTarget target = CardTarget::None;
    bool ignoreBlock = false;
    bool fixedValue = false;
    int healthPercent = 0;
    int xMultiplier = 0;
    int xOffset = 0;
};

struct Card {
    // 前五个字段保持原顺序，兼容原来的：
    // {"strike", "Card A", 1, 6, 0}
    std::string id;
    std::string name;
    int cost = 0;
    int damage = 0;
    int block = 0;

    std::string description;

    CardType type = CardType::Attack;
    CardTarget target = CardTarget::None;
    CardRarity rarity = CardRarity::Common;

    bool retain = false;
    bool exhaust = false;
    bool ethereal = false;
    bool upgradedEthereal = false;

    // 非空时，只执行 effects，不再额外执行 damage/block。
    std::vector<EffectSpec> effects;

    // 费用 -1 和空效果列表表示沿用基础值。
    int upgradedCost = -1;
    bool upgradedRetain = false;
    std::vector<EffectSpec> upgradedEffects;
    bool losesEtherealOnUpgrade = false;
    int costReductionOnRetain = 0;
    std::vector<std::string> tags;
    bool innate = false;
    bool upgradedInnate = false;
    bool isXCost = false;

    // 空字符串表示通用牌（如基础打击/防御）；其余牌仅属于对应角色。
    std::string characterId;
};
inline bool hasTag(const Card& card, const std::string& tag)
{
    return std::find(card.tags.begin(), card.tags.end(), tag) != card.tags.end();
}

inline bool effectiveInnate(const Card& card, bool upgraded)
{
    return card.innate || (upgraded && card.upgradedInnate);
}

/// 返回升级后的展示/结算用卡牌数据（不影响原卡牌定义）。
inline Card upgradedCard(const Card& base)
{
    Card card = base;
    if (base.upgradedCost >= 0) card.cost = base.upgradedCost;
    if (!base.upgradedEffects.empty()) card.effects = base.upgradedEffects;
    card.retain = base.retain || base.upgradedRetain;
    card.ethereal = !base.losesEtherealOnUpgrade && (base.ethereal || base.upgradedEthereal);
    // 描述必须按升级后的数值重新生成，不能沿用卡面上的旧文字。
    card.description.clear();
    return card;
}
} // namespace battle
