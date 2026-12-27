#pragma once

#include "battle/EntityDefinition.h"

namespace content {

inline battle::EntityDefinition getTestEnemyDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "test_guard";
    enemy.name = "测试守卫";
    enemy.maxHealth = 40;

    EnemyAction attack;
    attack.kind = EnemyActionKind::Attack;
    attack.amount = 3;
    attack.hits = 2;

    EnemyAction block;
    block.kind = EnemyActionKind::Block;
    block.amount = 6;

    EnemyIntentSpec first;
    first.name = "连击";
    first.description = "攻击两次，每次基础伤害三点。";
    first.actions = {attack};

    EnemyIntentSpec second;
    second.name = "防守";
    second.description = "获得六点防御。";
    second.actions = {block};

    enemy.pattern = {first, second};

    enemy.phaseTwoHealthPercent = 50;

    attack.amount = 5;
    attack.hits = 2;

    EnemyIntentSpec enraged;
    enraged.name = "强化连击";
    enraged.description = "攻击两次，每次基础伤害五点，然后获得六点防御。";
    enraged.actions = {attack, block};

    enemy.phaseTwoPattern = {enraged};

    return enemy;
}

// 普通小怪（名字、id 暂为占位，确认后再改）：
// 45 点生命，三回合循环：
//   第 1 回合：攻击 7。
//   第 2 回合：攻击 2 点 4 次。
//   第 3 回合：不攻击，获得 2 点力量，并获得 11 点格挡。
// 力量和格挡都由现有 EnemyAction 直接支持，不需要 A 改引擎。
inline battle::EntityDefinition getBruteDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "brute";
    enemy.name = "普通小怪";
    enemy.maxHealth = 45;

    EnemyAction heavyAttack;
    heavyAttack.kind = EnemyActionKind::Attack;
    heavyAttack.amount = 7;
    heavyAttack.hits = 1;

    EnemyAction flurry;
    flurry.kind = EnemyActionKind::Attack;
    flurry.amount = 2;
    flurry.hits = 4;

    // targetPlayer = false：把力量施加给自己。
    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyAction guard;
    guard.kind = EnemyActionKind::Block;
    guard.amount = 11;

    EnemyIntentSpec first;
    first.name = "重击";
    first.description = "攻击 7 点。";
    first.actions = {heavyAttack};

    EnemyIntentSpec second;
    second.name = "连打";
    second.description = "攻击 2 点 4 次。";
    second.actions = {flurry};

    EnemyIntentSpec third;
    third.name = "蓄力";
    third.description = "获得 2 点力量，并获得 11 点格挡。";
    third.actions = {strengthen, guard};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 潮湿海螺：45 点生命，三回合循环：
//   第 1 回合：攻击 7。
//   第 2 回合：获得 1 点力量，并给予玩家 1 层虚弱。
//   第 3 回合：攻击 2 点 3 次（第 2 回合力量 +1 后实际为 3 点 3 次）。
// 全部可由现有 EnemyAction 表达，不需要 A 改引擎。
inline battle::EntityDefinition getWetConchDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "wet_conch";
    enemy.name = "潮湿海螺";
    enemy.maxHealth = 45;

    EnemyAction shellStrike;
    shellStrike.kind = EnemyActionKind::Attack;
    shellStrike.amount = 7;
    shellStrike.hits = 1;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 1;
    strengthen.targetPlayer = false;

    EnemyAction weaken;
    weaken.kind = EnemyActionKind::ApplyStatus;
    weaken.status = StatusKind::Weak;
    weaken.amount = 1;
    weaken.targetPlayer = true;

    EnemyAction multiStrike;
    multiStrike.kind = EnemyActionKind::Attack;
    multiStrike.amount = 2;
    multiStrike.hits = 3;

    EnemyIntentSpec first;
    first.name = "螺壳撞击";
    first.description = "攻击 7 点。";
    first.actions = {shellStrike};

    EnemyIntentSpec second;
    second.name = "潮汐";
    second.description = "获得 1 点力量，并给予 1 层虚弱。";
    second.actions = {strengthen, weaken};

    EnemyIntentSpec third;
    third.name = "连续潮击";
    third.description = "攻击 2 点 3 次。";
    third.actions = {multiStrike};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 大史莱姆（基础形态）：
// 60 点生命，两回合循环：
//   第 1 回合：攻击 6。
//   第 2 回合：攻击 3 点 3 次，然后获得 2 点力量。
// 特殊机制“分裂”：生命降到一半（默认按 50%，即 <= 30）以下时，
// 意图会立刻改为“分裂”，下个敌方回合由 Battle 的 Split 动作结算，
// 分裂成两只小史莱姆。
inline battle::EntityDefinition getBigSlimeDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "big_slime";
    enemy.name = "大史莱姆";
    enemy.maxHealth = 60;

    EnemyAction slam;
    slam.kind = EnemyActionKind::Attack;
    slam.amount = 6;
    slam.hits = 1;

    EnemyAction multiSlam;
    multiSlam.kind = EnemyActionKind::Attack;
    multiSlam.amount = 3;
    multiSlam.hits = 3;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyIntentSpec first;
    first.name = "黏液拍击";
    first.description = "攻击 6 点。";
    first.actions = {slam};

    EnemyIntentSpec second;
    second.name = "黏液连击";
    second.description = "攻击 3 点 3 次，然后获得 2 点力量。";
    second.actions = {multiSlam, strengthen};

    enemy.pattern = {first, second};

    // 生命降到 50% 以下时切换为分裂意图。
    EnemyAction split;
    split.kind = EnemyActionKind::Split;
    split.splitCount = 2;
    split.spawnEnemyId = "small_slime";

    EnemyIntentSpec splitIntent;
    splitIntent.name = "分裂";
    splitIntent.description = "分裂成两只小史莱姆。";
    splitIntent.actions = {split};

    enemy.phaseTwoHealthPercent = 50;
    enemy.phaseTwoPattern = {splitIntent};

    return enemy;
}

// 小史莱姆：大史莱姆分裂后的形态。
// 两回合循环：
//   第 1 回合：攻击 5（基础值，受继承的力量加成）。
//   第 2 回合：攻击 2 点 3 次（基础值，受继承的力量加成）。
// 小史莱姆自己不会再获得力量。
// maxHealth 只是定义上的默认值；实际分裂时引擎应把生命设为
// 大史莱姆分裂时的当前生命，并继承大史莱姆的力量和玩家施加的负面状态。
inline battle::EntityDefinition getSmallSlimeDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "small_slime";
    enemy.name = "小史莱姆";
    enemy.maxHealth = 30;

    EnemyAction poke;
    poke.kind = EnemyActionKind::Attack;
    poke.amount = 5;
    poke.hits = 1;

    EnemyAction multiPoke;
    multiPoke.kind = EnemyActionKind::Attack;
    multiPoke.amount = 2;
    multiPoke.hits = 3;

    EnemyIntentSpec first;
    first.name = "黏液冲击";
    first.description = "攻击 5 点。";
    first.actions = {poke};

    EnemyIntentSpec second;
    second.name = "黏液连打";
    second.description = "攻击 2 点 3 次。";
    second.actions = {multiPoke};

    enemy.pattern = {first, second};

    return enemy;
}

// 异鸟（精英怪，id 暂定 strange_bird）：
// 90 点生命，三回合循环：
//   第 1 回合：攻击 14。
//   第 2 回合：攻击 3 点 3 次，然后获得 2 点力量。
//   第 3 回合：攻击 8，然后给予玩家 2 层易伤。
// 全部可由现有 EnemyAction 表达，不需要 A 改引擎。
inline battle::EntityDefinition getStrangeBirdDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "strange_bird";
    enemy.name = "异鸟";
    enemy.maxHealth = 90;

    EnemyAction peck;
    peck.kind = EnemyActionKind::Attack;
    peck.amount = 14;
    peck.hits = 1;

    EnemyAction talons;
    talons.kind = EnemyActionKind::Attack;
    talons.amount = 3;
    talons.hits = 3;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyAction strikeAndCurse;
    strikeAndCurse.kind = EnemyActionKind::Attack;
    strikeAndCurse.amount = 8;
    strikeAndCurse.hits = 1;

    EnemyAction expose;
    expose.kind = EnemyActionKind::ApplyStatus;
    expose.status = StatusKind::Vulnerable;
    expose.amount = 2;
    expose.targetPlayer = true;

    EnemyIntentSpec first;
    first.name = "俯冲";
    first.description = "攻击 14 点。";
    first.actions = {peck};

    EnemyIntentSpec second;
    second.name = "碎羽爪击";
    second.description = "攻击 3 点 3 次，然后获得 2 点力量。";
    second.actions = {talons, strengthen};

    EnemyIntentSpec third;
    third.name = "诅咒啄击";
    third.description = "攻击 8 点，并给予 2 层易伤。";
    third.actions = {strikeAndCurse, expose};

    enemy.pattern = {first, second, third};

    return enemy;
}

// 下水道蚌（id 暂定 sewer_clam）：
// 45 点生命，初始拥有 9 层覆甲，三回合循环：
//   第 1 回合：攻击 5。
//   第 2 回合：攻击 7。
//   第 3 回合：攻击 3 点 2 次，然后获得 2 点力量。
// 覆甲机制（每个回合开始时获得等同层数的护甲，每个回合结束后层数 -1）
// 尚未接入引擎：需要 A 增加覆甲状态与 EntityDefinition 的初始状态字段，
// 等 A 实现后再在这里加上初始 9 层覆甲。
inline battle::EntityDefinition getSewerClamDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "sewer_clam";
    enemy.name = "下水道蚌";
    enemy.maxHealth = 45;

    EnemyAction bite;
    bite.kind = EnemyActionKind::Attack;
    bite.amount = 5;
    bite.hits = 1;

    EnemyAction clamp;
    clamp.kind = EnemyActionKind::Attack;
    clamp.amount = 7;
    clamp.hits = 1;

    EnemyAction multiBite;
    multiBite.kind = EnemyActionKind::Attack;
    multiBite.amount = 3;
    multiBite.hits = 2;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 2;
    strengthen.targetPlayer = false;

    EnemyIntentSpec first;
    first.name = "蚌击";
    first.description = "攻击 5 点。";
    first.actions = {bite};

    EnemyIntentSpec second;
    second.name = "夹击";
    second.description = "攻击 7 点。";
    second.actions = {clamp};

    EnemyIntentSpec third;
    third.name = "多重咬合";
    third.description = "攻击 3 点 2 次，然后获得 2 点力量。";
    third.actions = {multiBite, strengthen};

    enemy.pattern = {first, second, third};

    // TODO(等 A 实现覆甲)：初始 9 层覆甲。

    return enemy;
}

// 戒律钟僧（精英，id 暂定 bell_monk）：
// 80 点生命。
// 被动（待 A 实现）：每个玩家回合内，玩家每打出第 3 张牌（第 6、9…张同理），
//   对玩家造成 3 点可被格挡的伤害；回合结束重新计数。
// 意图三回合循环：
//   第 1 回合：攻击 8。
//   第 2 回合：获得 10 点格挡，获得 1 点力量。
//   第 3 回合：攻击 2 点 3 次（获得 1 点力量后实际为 3 点 3 次）。
inline battle::EntityDefinition getBellMonkDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "bell_monk";
    enemy.name = "戒律钟僧";
    enemy.maxHealth = 80;

    EnemyAction strike;
    strike.kind = EnemyActionKind::Attack;
    strike.amount = 8;
    strike.hits = 1;

    EnemyAction guard;
    guard.kind = EnemyActionKind::Block;
    guard.amount = 10;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 1;
    strengthen.targetPlayer = false;

    EnemyAction toll;
    toll.kind = EnemyActionKind::Attack;
    toll.amount = 2;
    toll.hits = 3;

    EnemyIntentSpec first;
    first.name = "钟击";
    first.description = "攻击 8 点。";
    first.actions = {strike};

    EnemyIntentSpec second;
    second.name = "入定";
    second.description = "获得 10 点格挡，并获得 1 点力量。";
    second.actions = {guard, strengthen};

    EnemyIntentSpec third;
    third.name = "连钟";
    third.description = "攻击 2 点 3 次。";
    third.actions = {toll};

    enemy.pattern = {first, second, third};

    // TODO(等 A 实现敌人被动)：每回合玩家第 3/6/... 张牌造成 3 点伤害。

    return enemy;
}

// 鬼祟珊瑚群（精英，id 暂定 eerie_coral）：
// 75 点生命。
// 被动（待 A 实现）：每个回合内最多受到 20 点伤害。
// 意图四回合循环：
//   第 1 回合：不攻击，下回合开始时获得 10 点防御。
//   第 2 回合：攻击 10。
//   第 3 回合：攻击 8，并获得 3 点力量。
//   第 4 回合：攻击 5 点 2 次（获得 3 点力量后实际为 8 点 2 次）。
inline battle::EntityDefinition getEerieCoralDefinition()
{
    using namespace battle;

    EntityDefinition enemy;
    enemy.id = "eerie_coral";
    enemy.name = "鬼祟珊瑚群";
    enemy.maxHealth = 75;

    EnemyAction strikeTen;
    strikeTen.kind = EnemyActionKind::Attack;
    strikeTen.amount = 10;
    strikeTen.hits = 1;

    EnemyAction strikeEight;
    strikeEight.kind = EnemyActionKind::Attack;
    strikeEight.amount = 8;
    strikeEight.hits = 1;

    EnemyAction strengthen;
    strengthen.kind = EnemyActionKind::ApplyStatus;
    strengthen.status = StatusKind::Strength;
    strengthen.amount = 3;
    strengthen.targetPlayer = false;

    EnemyAction doubleStrike;
    doubleStrike.kind = EnemyActionKind::Attack;
    doubleStrike.amount = 5;
    doubleStrike.hits = 2;

    // 第 1 回合本身不行动；真正的“下回合开始时 +10 格挡”需要 A 的延迟动作，
    // 目前先用 0 格挡占位，保证意图循环是 4 回合。
    EnemyAction waitPlaceholder;
    waitPlaceholder.kind = EnemyActionKind::Block;
    waitPlaceholder.amount = 0;

    EnemyIntentSpec first;
    first.name = "珊瑚蓄势";
    first.description = "不攻击；下回合开始时获得 10 点防御。";
    first.actions = {waitPlaceholder};

    EnemyIntentSpec second;
    second.name = "尖刺穿刺";
    second.description = "攻击 10 点。";
    second.actions = {strikeTen};

    EnemyIntentSpec third;
    third.name = "珊瑚生长";
    third.description = "攻击 8 点，并获得 3 点力量。";
    third.actions = {strikeEight, strengthen};

    EnemyIntentSpec fourth;
    fourth.name = "群刺";
    fourth.description = "攻击 5 点 2 次。";
    fourth.actions = {doubleStrike};

    enemy.pattern = {first, second, third, fourth};

    // TODO(等 A 实现)：
    // 1. 每回合最多受到 20 点伤害的被动；
    // 2. 第 1 回合“下回合开始时获得 10 点格挡”的延迟动作（把 waitPlaceholder 换成它）。

    return enemy;
}

} // namespace content