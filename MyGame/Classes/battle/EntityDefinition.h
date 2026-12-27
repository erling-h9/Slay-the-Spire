#pragma once

#include "Card.h"

#include <string>
#include <vector>

namespace battle {

enum class EnemyActionKind {
    Attack,
    Block,
    ApplyStatus,
    Split,
    DelayApplyStatus,
    DelayBlock
};

struct EnemyAction {
    EnemyActionKind kind = EnemyActionKind::Attack;
    int amount = 0;
    int hits = 1;

    StatusKind status = StatusKind::Strength;
    bool targetPlayer = false;
// 非空时，ApplyStatus 对指定 id 的另一名存活敌人生效。
// 例如小啃兽一号给 biter_second 加力量。
std::string targetEnemyId;
    // -1 表示不使用条件分支。
    // 若执行该动作时玩家防御达到阈值，改用 alternativeAmount。
    int playerBlockThreshold = -1;
    int alternativeAmount = 0;
    int splitCount = 2;
    std::string spawnEnemyId;
};

struct EnemyIntentSpec {
    std::string name;
    std::string description;
    std::vector<EnemyAction> actions;
    // true 表示引擎仍执行 actions，但 UI 不显示这个意图。
bool hidden = false;
};
enum class EnemyRank { Normal, Elite, Boss };
struct EntityDefinition {
    // 保留原有前三个字段的顺序。
    std::string id;
    std::string name;
    int maxHealth = 0;

    std::vector<EnemyIntentSpec> pattern;

    // 0 表示没有二阶段；50 表示生命不超过最大生命的 50%。
    int phaseTwoHealthPercent = 0;
    std::vector<EnemyIntentSpec> phaseTwoPattern;
    // 非空时：指定 id 的敌人死亡后，本敌人永久切换到
// phaseTwoPattern，并从 phaseTwoPattern 的第一个意图开始。
std::string switchPatternWhenEnemyDead;
    EnemyRank rank = EnemyRank::Normal;
    int initialPlatedArmor = 0;
    // 为将来的人工制品等“开局状态”保留；0 表示没有。
    int initialArtifact = 0;

    // 0 表示没有“玩家每打 N 张牌后反击”的被动。
    int punishEveryNCards = 0;
    int punishCardsDamage = 0;

    // 0 表示本玩家回合受到的生命伤害不设上限。
    int maxDamagePerPlayerTurn = 0;
};

} // namespace battle
