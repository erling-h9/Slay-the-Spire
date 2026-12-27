#include "CardDatabase.h"

namespace content {
namespace {

battle::EffectSpec makeEffect(
    battle::EffectKind kind,
    int amount = 0)
{
    battle::EffectSpec effect;
    effect.kind = kind;
    effect.amount = amount;
    return effect;
}

battle::Card makeCalm()
{
    battle::Card card;

    card.id = "calm";
    card.name = "平静";
    card.cost = 2;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Starter;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 8));

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Calm;
    card.effects.push_back(enter);

    card.upgradedCost = 1;

    return card;
}

battle::Card makeWrath()
{
    battle::Card card;

    card.id = "wrath";
    card.name = "愤怒";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Starter;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 9));

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Wrath;
    card.effects.push_back(enter);

    card.upgradedCost = 1;

    return card;
}

battle::Card makeMilkEggCard()
{
    battle::Card card;

    card.id = "milk_egg_card";
    card.name = "奶蛋";
    card.cost = 0;
    card.type = battle::CardType::Skill;
    card.retain = true;
    card.exhaust = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::GainEnergy, 1));

    return card;
}

battle::Card makeMilkCombo()
{
    battle::Card card;

    card.id = "milk_combo";
    card.name = "奶龙连击";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::RandomEnemy;

    auto hit = makeEffect(battle::EffectKind::Damage, 3);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 3;

    card.effects.push_back(hit);

    hit.times = 4;
    card.upgradedEffects.push_back(hit);

    return card;
}

battle::Card makeMilkLaugh()
{
    battle::Card card;

    card.id = "milk_laugh";
    card.name = "奶龙大笑";
    card.cost = 1;
    card.type = battle::CardType::Skill;

    auto exit = makeEffect(battle::EffectKind::ExitStance);
    exit.condition = battle::EffectCondition::InStanceCalm;

    auto draw = makeEffect(battle::EffectKind::Draw, 3);
    draw.condition = battle::EffectCondition::InStanceCalm;

    card.effects.push_back(exit);
    card.effects.push_back(draw);

    card.upgradedRetain = true;

    return card;
}

battle::Card makeMilkGloom()
{
    battle::Card card;

    card.id = "milk_gloom";
    card.name = "奶龙忧郁";
    card.cost = 2;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 12));

    // 升级只改护甲，保留不变。
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Block, 16));

    return card;
}

battle::Card makeGlance()
{
    battle::Card card;

    card.id = "glance";
    card.name = "惊鸿一瞥";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Common;

    // 每有一名存活敌人，就结算一次“全体 10 点”。
    auto aoe = makeEffect(battle::EffectKind::DamageAll, 10);
    aoe.repeat = battle::RepeatMode::PerEnemy;
    card.effects.push_back(aoe);

    aoe.amount = 12;
    card.upgradedEffects.push_back(aoe);

    return card;
}

battle::Card makeMeditate()
{
    battle::Card card;

    card.id = "meditate";
    card.name = "沉思";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;
    card.exhaust = true;

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Calm;
    card.effects.push_back(enter);

    card.upgradedCost = 0;

    return card;
}

battle::Card makeProstration()
{
    battle::Card card;

    card.id = "prostration";
    card.name = "五体投地";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 5));
    card.effects.push_back(
        makeEffect(battle::EffectKind::Block, 5));

    // 意图是攻击 → 虚弱；否则 → 易伤。
    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 1;
    weak.condition = battle::EffectCondition::TargetIntentAttack;
    card.effects.push_back(weak);

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 1;
    vulnerable.condition = battle::EffectCondition::TargetIntentNotAttack;
    card.effects.push_back(vulnerable);

    // 升级：伤害/护甲 5 → 7，异常状态不变。
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Damage, 7));
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Block, 7));
    card.upgradedEffects.push_back(weak);
    card.upgradedEffects.push_back(vulnerable);

    return card;
}

battle::Card makeCrescendo()
{
    battle::Card card;

    card.id = "crescendo";
    card.name = "渐强";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;
    card.exhaust = true;

    auto enter = makeEffect(battle::EffectKind::EnterStance);
    enter.stance = battle::StanceKind::Wrath;
    card.effects.push_back(enter);

    card.upgradedCost = 0;

    return card;
}

battle::Card makePrayer()
{
    battle::Card card;

    card.id = "prayer";
    card.name = "祈祷";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Common;

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 1;
    card.effects.push_back(vulnerable);

    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 1;
    card.effects.push_back(weak);

    auto upgradedVulnerable = vulnerable;
    upgradedVulnerable.statusStacks = 2;
    auto upgradedWeak = weak;
    upgradedWeak.statusStacks = 2;
    card.upgradedEffects.push_back(upgradedVulnerable);
    card.upgradedEffects.push_back(upgradedWeak);

    return card;
}
battle::Card makeClearMind()
{
    battle::Card card;
    card.id = "clear_mind";
    card.name = "化智为空";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Draw, 2));
    card.effects.push_back(
        makeEffect(battle::EffectKind::ExitStance));

    auto upgradedDraw = makeEffect(battle::EffectKind::Draw, 3);
    card.upgradedEffects.push_back(upgradedDraw);
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::ExitStance));

    return card;
}

battle::Card makeIndignation()
{
    battle::Card card;
    card.id = "indignation";
    card.name = "义愤填膺";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Uncommon;
    card.target = battle::CardTarget::AllEnemies;

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 3;
    vulnerable.condition = battle::EffectCondition::InStanceWrath;
    vulnerable.target = battle::CardTarget::AllEnemies;
    card.effects.push_back(vulnerable);

    auto enterWrath = makeEffect(battle::EffectKind::EnterStance);
    enterWrath.stance = battle::StanceKind::Wrath;
    enterWrath.condition = battle::EffectCondition::NotInStanceWrath;
    card.effects.push_back(enterWrath);

    auto upgradedVulnerable = vulnerable;
    upgradedVulnerable.statusStacks = 5;

    card.upgradedEffects.push_back(upgradedVulnerable);
    card.upgradedEffects.push_back(enterWrath);

    return card;
}

battle::Card makeWorship()
{
    battle::Card card;
    card.id = "worship";
    card.name = "敬拜";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects.push_back(
        makeEffect(battle::EffectKind::GainMantra, 5));

    card.upgradedRetain = true;

    return card;
}

battle::Card makeRoundhouseKick()
{
    battle::Card card;
    card.id = "roundhouse_kick";
    card.name = "回环踢";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 15));
    card.effects.push_back(
        makeEffect(battle::EffectKind::Draw, 2));

    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Damage, 20));
    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Draw, 2));

    return card;
}

battle::Card makeWallop()
{
    battle::Card card;
    card.id = "wallop";
    card.name = "当头棒喝";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects.push_back(
        makeEffect(battle::EffectKind::DamageThenBlockEqual, 9));

    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::DamageThenBlockEqual, 12));

    return card;
}

battle::Card makeSandsOfTime()
{
    battle::Card card;
    card.id = "sands_of_time";
    card.name = "时之沙";
    card.cost = 4;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;
    card.retain = true;
    card.costReductionOnRetain = 1;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 20));

    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Damage, 26));

    return card;
}

battle::Card makeBlasphemy()
{
    battle::Card card;
    card.id = "blasphemy";
    card.name = "渎神";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;

    auto enterDivinity = makeEffect(
        battle::EffectKind::EnterStance);
    enterDivinity.stance = battle::StanceKind::Divinity;

    card.effects.push_back(enterDivinity);
    card.effects.push_back(
        makeEffect(battle::EffectKind::QueueDeath));

    card.upgradedRetain = true;

    return card;
}

battle::Card makeRagnarok()
{
    battle::Card card;
    card.id = "ragnarok";
    card.name = "诸神之黄昏";
    card.cost = 3;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::RandomEnemy;
    card.rarity = battle::CardRarity::Rare;

    auto hit = makeEffect(
        battle::EffectKind::Damage, 5);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 5;
    card.effects.push_back(hit);

    auto upgradedHit = hit;
    upgradedHit.amount = 6;
    upgradedHit.times = 6;
    card.upgradedEffects.push_back(upgradedHit);

    return card;
}

battle::Card makeScrawl()
{
    battle::Card card;
    card.id = "scrawl";
    card.name = "潦草急就";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Draw, 10));

    card.upgradedCost = 0;

    return card;
}

battle::Card makeVault()
{
    battle::Card card;
    card.id = "vault";
    card.name = "腾跃";
    card.cost = 3;
    card.type = battle::CardType::Skill;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::ExtraTurn));

    card.upgradedCost = 2;

    return card;
}

battle::Card makeDragonForm()
{
    battle::Card card;
    card.id = "dragon_form";
    card.name = "真龙形态";
    card.cost = 3;
    card.type = battle::CardType::Power;
    card.rarity = battle::CardRarity::Rare;
    card.ethereal = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::AddPower));

    card.losesEtherealOnUpgrade = true;

    return card;
}

battle::Card makeDevotion()
{
    battle::Card card;
    card.id = "devotion";
    card.name = "虔信";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.rarity = battle::CardRarity::Rare;

    card.effects = {makeEffect(battle::EffectKind::AddPower, 2)};
    card.upgradedEffects = {makeEffect(battle::EffectKind::AddPower, 3)};

    return card;
}

battle::Card makeBrilliance()
{
    battle::Card card;
    card.id = "brilliance";
    card.name = "光辉";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;

    card.effects.push_back(
        makeEffect(battle::EffectKind::DamageWithMantra, 12));

    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::DamageWithMantra, 16));

    return card;
}

battle::Card makeLessonLearned()
{
    battle::Card card;
    card.id = "lesson_learned";
    card.name = "勤学精进";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;

    card.effects.push_back(
        makeEffect(battle::EffectKind::Damage, 10));

    card.upgradedEffects.push_back(
        makeEffect(battle::EffectKind::Damage, 15));

    return card;
}

battle::Card makeTantrum()
{
    battle::Card card;

    card.id = "tantrum";
    card.name = "发泄";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::RandomEnemy;
    card.rarity = battle::CardRarity::Uncommon;
    card.retain = true;
    card.exhaust = true;

    auto hit = makeEffect(battle::EffectKind::Damage, 3);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 3;
    card.effects.push_back(hit);

    // 升级：3 点伤害 ×3 → 3 点伤害 ×4。
    hit.times = 4;
    card.upgradedEffects.push_back(hit);

    return card;
}

battle::Card makeKai()
{
    battle::Card card;
    card.id = "kai";
    card.name = "解";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Starter;
    card.tags = {"slash"};
    card.characterId = "sukuna";

    auto hit = makeEffect(battle::EffectKind::Damage, 2);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 4;
    hit.target = battle::CardTarget::SingleEnemy;
    card.effects = {hit};

    hit.amount = 3;
    card.upgradedEffects = {hit};

    return card;
}
battle::Card makeHachi()
{
    battle::Card card;
    card.id = "hachi";
    card.name = "捌";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Starter;
    card.tags = {"slash"};
    card.characterId = "sukuna";

    auto firstHit = makeEffect(battle::EffectKind::Damage, 10);
    firstHit.target = battle::CardTarget::SingleEnemy;

    auto bonusHit = makeEffect(battle::EffectKind::Damage, 4);
    bonusHit.target = battle::CardTarget::SingleEnemy;
    bonusHit.condition =
        battle::EffectCondition::TargetHealthAtLeastPercent;
    bonusHit.healthPercent = 50;

    card.effects = {firstHit, bonusHit};

    firstHit.amount = 12;
    bonusHit.amount = 6;
    card.upgradedEffects = {firstHit, bonusHit};

    return card;
}

battle::Card makeHachiSpiderweb()
{
    battle::Card card;
    card.id = "hachi_spiderweb";
    card.name = "捌·蜘蛛之网";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"slash"};

    auto hits = makeEffect(battle::EffectKind::DamageAll, 4);
    hits.repeat = battle::RepeatMode::Times;
    hits.times = 2;

    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 1;
    weak.target = battle::CardTarget::AllEnemies;

    card.effects = {hits, weak};

    auto upgradedWeak = weak;
    upgradedWeak.statusStacks = 2;
    card.upgradedEffects = {hits, upgradedWeak};

    return card;
}

battle::Card makeKaiSlash()
{
    battle::Card card;
    card.id = "kai_slash";
    card.name = "解·斩";
    card.cost = 0;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"slash"};

    card.effects = {
        makeEffect(battle::EffectKind::Damage, 4),
        makeEffect(battle::EffectKind::Draw, 1)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::Damage, 7),
        makeEffect(battle::EffectKind::Draw, 1)
    };

    return card;
}

battle::Card makeChantScaleReversal()
{
    battle::Card card;
    card.id = "chant_scale_reversal";
    card.name = "咒词咏唱·「龙鳞」「反发」";
    card.cost = 2;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Common;

    card.effects = {
        makeEffect(battle::EffectKind::Block, 8),
        makeEffect(battle::EffectKind::DelayEnergy, 1),
        makeEffect(battle::EffectKind::DelayDraw, 2)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::Block, 11),
        makeEffect(battle::EffectKind::DelayEnergy, 1),
        makeEffect(battle::EffectKind::DelayDraw, 2)
    };

    return card;
}

battle::Card makeIgnite()
{
    battle::Card card;
    card.id = "ignite";
    card.name = "点火";
    card.cost = 0;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"fire"};

    card.effects = {
        makeEffect(battle::EffectKind::Damage, 2),
        makeEffect(battle::EffectKind::ApplyBurn, 2)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::Damage, 2),
        makeEffect(battle::EffectKind::ApplyBurn, 3)
    };

    return card;
}

battle::Card makeCombust()
{
    battle::Card card;
    card.id = "combust";
    card.name = "燃烧";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;
    card.retain = true;
    card.tags = {"fire"};

    card.effects = {
        makeEffect(battle::EffectKind::ApplyBurn, 7)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::ApplyBurn, 10)
    };

    return card;
}

battle::Card makeReverseTechnique()
{
    battle::Card card;
    card.id = "reverse_technique";
    card.name = "反转术式";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;
    card.exhaust = true;

    card.effects = {
        makeEffect(battle::EffectKind::Heal, 7),
        makeEffect(battle::EffectKind::GainEnergy, 1),
        makeEffect(battle::EffectKind::Draw, 1)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::Heal, 7),
        makeEffect(battle::EffectKind::GainEnergy, 1),
        makeEffect(battle::EffectKind::Draw, 2)
    };

    return card;
}

battle::Card makeDustExplosion()
{
    battle::Card card;
    card.id = "dust_explosion";
    card.name = "粉尘爆炸";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::AllEnemies;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::DetonateDust)
    };

    return card;
}

battle::Card makeFurnaceOpen()
{
    battle::Card card;
    card.id = "furnace_open";
    card.name = "灶·开";
    card.cost = 3;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;

    card.effects = {
        makeEffect(battle::EffectKind::DetonateBurnAndDust)
    };
    card.upgradedCost = 2;

    return card;
}

battle::Card makeMahoraga()
{
    battle::Card card;
    card.id = "mahoraga";
    card.name = "八握剑异戒神将·魔虚罗";
    card.cost = 3;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Rare;

    auto intangible = makeEffect(battle::EffectKind::ApplyStatus);
    intangible.status = battle::StatusKind::Intangible;
    intangible.statusStacks = 2;
    intangible.target = battle::CardTarget::Self;

    card.effects = {intangible};
    card.upgradedInnate = true;

    return card;
}

battle::Card makeTenAgito()
{
    battle::Card card;
    card.id = "ten_agito";
    card.name = "十影·嵌合兽·颚吐";
    card.cost = 3;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;
    card.tags = {"ten_shadows"};

    auto block = makeEffect(battle::EffectKind::Block, 30);
    block.target = battle::CardTarget::Self;

    auto damage = makeEffect(battle::EffectKind::Damage, 15);
    damage.target = battle::CardTarget::SingleEnemy;

    auto weak = makeEffect(battle::EffectKind::ApplyStatus);
    weak.status = battle::StatusKind::Weak;
    weak.statusStacks = 3;
    weak.target = battle::CardTarget::SingleEnemy;

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 3;
    vulnerable.target = battle::CardTarget::SingleEnemy;

    card.effects = {block, damage, weak, vulnerable};
    card.upgradedCost = 2;
    card.upgradedEffects = card.effects;

    return card;
}

battle::Card makeVowStart()
{
    battle::Card card;
    card.id = "vow_start";
    card.name = "束缚·启动";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Rare;
    card.exhaust = true;

    card.effects = {
        makeEffect(battle::EffectKind::GainEnergy, 3),
        makeEffect(battle::EffectKind::Draw, 3),
        makeEffect(battle::EffectKind::LoseHealth, 6)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::GainEnergy, 3),
        makeEffect(battle::EffectKind::Draw, 4),
        makeEffect(battle::EffectKind::LoseHealth, 6)
    };

    return card;
}
battle::Card makeKaiCombo()
{
    battle::Card card;
    card.id = "kai_combo";
    card.name = "解·连斩";
    card.cost = 1;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"slash"};

    auto hit = makeEffect(battle::EffectKind::Damage, 2);
    hit.repeat = battle::RepeatMode::Times;
    hit.times = 3;
    hit.target = battle::CardTarget::SingleEnemy;
    card.effects = {hit};

    hit.amount = 3;
    card.upgradedEffects = {hit};

    return card;
}

battle::Card makeChantMeteor()
{
    battle::Card card;
    card.id = "chant_meteor";
    card.name = "咒词咏唱·「成双之流星」";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Common;

    card.effects = {
        makeEffect(battle::EffectKind::BoostNextSlash)
    };
    card.upgradedRetain = true;

    return card;
}

battle::Card makeTenDogs()
{
    battle::Card card;
    card.id = "ten_dogs";
    card.name = "十影·玉犬";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"ten_shadows"};

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 3)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::AddPower, 4)
    };

    return card;
}

battle::Card makeTenElephant()
{
    battle::Card card;
    card.id = "ten_elephant";
    card.name = "十影·满象";
    card.cost = 2;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Common;
    card.tags = {"ten_shadows"};

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 5)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::AddPower, 7)
    };

    return card;
}

battle::Card makeVowFurnace()
{
    battle::Card card;
    card.id = "vow_furnace";
    card.name = "束缚·灶";
    card.cost = 2;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 1)
    };
    card.upgradedInnate = true;

    return card;
}

battle::Card makeKindle()
{
    battle::Card card;
    card.id = "kindle";
    card.name = "燃火";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 1)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::AddPower, 2)
    };

    return card;
}

battle::Card makeTenNue()
{
    battle::Card card;
    card.id = "ten_nue";
    card.name = "十影·鵺";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;
    card.tags = {"ten_shadows"};

    auto power = makeEffect(battle::EffectKind::AddPower, 5);
    card.effects = {power};

    auto vulnerable = makeEffect(battle::EffectKind::ApplyStatus);
    vulnerable.status = battle::StatusKind::Vulnerable;
    vulnerable.statusStacks = 1;
    vulnerable.target = battle::CardTarget::AllEnemies;

    card.upgradedEffects = {power, vulnerable};

    return card;
}

battle::Card makeShootFire()
{
    battle::Card card;
    card.id = "shoot_fire";
    card.name = "射火";
    card.cost = 0;
    card.isXCost = true;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Uncommon;
    card.exhaust = true;

    auto burn = makeEffect(battle::EffectKind::ApplyBurn, 0);
    burn.xMultiplier = 4;
    burn.xOffset = 0;

    auto strength = makeEffect(battle::EffectKind::ApplyStatus);
    strength.status = battle::StatusKind::Strength;
    strength.statusStacks = 0;
    strength.target = battle::CardTarget::Self;
    strength.xMultiplier = 1;
    strength.xOffset = -1;

    auto dexterity = makeEffect(battle::EffectKind::ApplyStatus);
    dexterity.status = battle::StatusKind::Dexterity;
    dexterity.statusStacks = 0;
    dexterity.target = battle::CardTarget::Self;
    dexterity.xMultiplier = 1;
    dexterity.xOffset = -1;

    card.effects = {burn, strength, dexterity};
    card.upgradedRetain = true;

    return card;
}

battle::Card makeVowSlash()
{
    battle::Card card;
    card.id = "vow_slash";
    card.name = "束缚·斩击";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 1)
    };
    card.upgradedInnate = true;

    return card;
}

battle::Card makeDomainChimera()
{
    battle::Card card;
    card.id = "domain_chimera";
    card.name = "领域展开·嵌合暗翳庭";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 0)
    };

    return card;
}

battle::Card makeDomainShrine()
{
    battle::Card card;
    card.id = "domain_shrine";
    card.name = "领域展开·伏魔御厨子";
    card.cost = 4;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Rare;
    card.retain = true;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 0)
    };
    card.upgradedInnate = true;

    return card;
}

battle::Card makeWorldSlash()
{
    battle::Card card;
    card.id = "world_slash";
    card.name = "空间斩";
    card.cost = 3;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Rare;
    card.tags = {"slash"};

    auto hit = makeEffect(battle::EffectKind::Damage, 30);
    hit.target = battle::CardTarget::SingleEnemy;
    hit.ignoreBlock = true;
    card.effects = {hit};

    hit.amount = 36;
    card.upgradedEffects = {hit};

    return card;
}

battle::Card makeMilkDescend()
{
    battle::Card card;
    card.id = "milk_descend";
    card.name = "奶龙下山";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 2)
    };
    card.upgradedCost = 0;

    return card;
}

battle::Card makeMentalFortress()
{
    battle::Card card;
    card.id = "mental_fortress";
    card.name = "心灵壁垒";
    card.cost = 1;
    card.type = battle::CardType::Power;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::AddPower, 4)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::AddPower, 6)
    };

    return card;
}

battle::Card makeRejectWithHand()
{
    battle::Card card;
    card.id = "reject_with_hand";
    card.name = "以手拒之";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Uncommon;
    card.exhaust = true;

    auto guard = makeEffect(battle::EffectKind::RejectWithHand, 5);
    guard.target = battle::CardTarget::SingleEnemy;
    card.effects = {guard};

    guard.amount = 7;
    card.upgradedEffects = {guard};

    return card;
}

battle::Card makeSignatureMove()
{
    battle::Card card;
    card.id = "signature_move";
    card.name = "招牌技";
    card.cost = 2;
    card.type = battle::CardType::Attack;
    card.target = battle::CardTarget::SingleEnemy;
    card.rarity = battle::CardRarity::Uncommon;

    auto hit = makeEffect(battle::EffectKind::Damage, 30);
    hit.target = battle::CardTarget::SingleEnemy;
    card.effects = {hit};

    hit.amount = 40;
    card.upgradedEffects = {hit};

    return card;
}

battle::Card makeFlameMark()
{
    battle::Card card;
    card.id = "flame_mark";
    card.name = "火焰纹";
    card.cost = 1;
    card.type = battle::CardType::Skill;
    card.target = battle::CardTarget::Self;
    card.rarity = battle::CardRarity::Uncommon;

    card.effects = {
        makeEffect(battle::EffectKind::BoostNextAttack, 6)
    };
    card.upgradedEffects = {
        makeEffect(battle::EffectKind::BoostNextAttack, 8)
    };

    return card;
}


} // namespace

const std::vector<battle::Card>& getAllCards()
{
    static const std::vector<battle::Card> cards = [] {
        std::vector<battle::Card> list = {
        [] {
            battle::Card card{"strike", "打击", 1, 6, 0};
            auto effect = makeEffect(battle::EffectKind::Damage, 9);
            effect.target = battle::CardTarget::SingleEnemy;
            card.upgradedEffects = {effect};
            return card;
        }(),
        [] {
            battle::Card card{"defend", "防御", 1, 0, 5};
            card.type = battle::CardType::Skill;
            card.upgradedEffects = {makeEffect(battle::EffectKind::Block, 8)};
            return card;
        }(),

        makeCalm(),
        makeWrath(),
        makeMilkEggCard(),
        makeMilkGloom(),
        makeMilkCombo(),
        makeMilkLaugh(),
        makeGlance(),
        makeMeditate(),
        makeProstration(),
        makeCrescendo(),
        makePrayer(),
        makeClearMind(),
        makeIndignation(),
        makeWorship(),
        makeRoundhouseKick(),
        makeWallop(),
        makeSandsOfTime(),
        makeBlasphemy(),
        makeRagnarok(),
        makeScrawl(),
        makeVault(),
        makeDragonForm(),
        makeDevotion(),
        makeBrilliance(),
        makeLessonLearned(),
        makeTantrum(),
        makeKai(),
        makeHachi(),
        makeHachiSpiderweb(),
        makeKaiSlash(),
        makeChantScaleReversal(),
        makeIgnite(),
        makeCombust(),
        makeReverseTechnique(),
        makeDustExplosion(),
        makeFurnaceOpen(),
        makeMahoraga(),
        makeTenAgito(),
        makeVowStart(),
        makeKaiCombo(),
        makeChantMeteor(),
        makeTenDogs(),
        makeTenElephant(),
        makeVowFurnace(),
        makeKindle(),
        makeTenNue(),
        makeShootFire(),
        makeVowSlash(),
        makeDomainChimera(),
        makeDomainShrine(),
        makeWorldSlash(),
        makeMilkDescend(),
        makeMentalFortress(),
        makeRejectWithHand(),
        makeSignatureMove(),
        makeFlameMark()
        };

        // 基础打击/防御为通用基础牌，且不能进入战后奖励。
        for (battle::Card& card : list) {
            if (card.id == "strike" || card.id == "defend") {
                card.characterId.clear();
                card.rarity = battle::CardRarity::Starter;
            } else if (card.characterId.empty()) {
                card.characterId = "milk_dragon";
            }
        }
        // 宿傩专属牌：标记归属，供 UI 专属牌池过滤与战斗校验使用。
        for (battle::Card& card : list) {
            if (card.id == "kai" || card.id == "hachi" ||
                card.id == "hachi_spiderweb" || card.id == "kai_slash" ||
                card.id == "kai_combo" || card.id == "chant_scale_reversal" ||
                card.id == "chant_meteor" || card.id == "ignite" ||
                card.id == "combust" || card.id == "reverse_technique" ||
                card.id == "dust_explosion" || card.id == "furnace_open" ||
                card.id == "mahoraga" || card.id == "ten_agito" ||
                card.id == "ten_dogs" || card.id == "ten_elephant" ||
                card.id == "vow_furnace" || card.id == "kindle" ||
                card.id == "ten_nue" || card.id == "shoot_fire" ||
                card.id == "vow_slash" || card.id == "domain_chimera" ||
                card.id == "domain_shrine" || card.id == "world_slash" ||
                card.id == "vow_start") {
                card.characterId = "sukuna";
            }
        }
        return list;
    }();

    return cards;
}

const battle::Card* findCard(const std::string& cardId)
{
    for (const battle::Card& card : getAllCards()) {
        if (card.id == cardId) {
            return &card;
        }
    }
    return nullptr;
}

bool isCardUpgradable(const battle::Card& card)
{
    return card.upgradedCost >= 0 ||
           !card.upgradedEffects.empty() ||
           card.upgradedRetain ||
           card.upgradedEthereal ||
           card.upgradedInnate ||
           card.losesEtherealOnUpgrade;
}

bool isCardUpgradable(const std::string& cardId)
{
    const battle::Card* card = findCard(cardId);
    return card != nullptr && isCardUpgradable(*card);
}

} // namespace content
