#include "ui/CardText.h"

#include <sstream>

using battle::Card;
using battle::CardTarget;
using battle::CardType;
using battle::EffectCondition;
using battle::EffectKind;
using battle::EffectSpec;
using battle::RepeatMode;
using battle::StanceKind;
using battle::StatusKind;

namespace {

std::string conditionSuffix(EffectCondition condition, int percent = 50) {
    switch (condition) {
        case EffectCondition::TargetIntentAttack:
            return "敌攻：";
        case EffectCondition::TargetIntentNotAttack:
            return "否则：";
        case EffectCondition::InStanceCalm:
            return "平静时：";
        case EffectCondition::InStanceWrath:
            return "愤怒时：";
        case EffectCondition::NotInStanceWrath:
            return "非愤怒时：";
        case EffectCondition::TargetHealthAtLeastPercent:
            return "目标生命≥" + std::to_string(percent) + "%：";
        default:
            return "";
    }
}

std::string describeEffect(const Card& card, const EffectSpec& e) {
    std::ostringstream out;
    const int percent = e.healthPercent > 0
        ? e.healthPercent : e.conditionPercent;
    const std::string prefix = conditionSuffix(e.condition, percent);
    const auto numberText = [&card](int base, int mult, int offset) {
        if (!card.isXCost || (mult == 0 && offset == 0)) {
            return std::to_string(base);
        }
        std::ostringstream t;
        if (mult == 1) t << "X";
        else t << mult << "X";
        if (offset > 0) t << "+" << offset;
        else if (offset < 0) t << offset;
        return t.str();
    };

    switch (e.kind) {
        case EffectKind::Damage:
            out << "造成 " << e.amount << " 伤害";
            if (e.repeat == RepeatMode::Times && e.times > 1) out << " ×" << e.times;
            if (e.repeat == RepeatMode::PerEnemy) out << "（每敌）";
            break;
        case EffectKind::DamageAll:
            out << "全体 " << e.amount << " 伤害";
            if (e.repeat == RepeatMode::PerEnemy) out << "（每敌）";
            break;
        case EffectKind::Block:
            out << "获得 " << e.amount << " 护甲";
            break;
        case EffectKind::Draw:
            out << "抽 " << e.amount << " 张";
            break;
        case EffectKind::GainEnergy:
            out << "获得 " << e.amount << " 能量";
            break;
        case EffectKind::ApplyStatus: {
            const CardTarget tgt = (e.target == CardTarget::None)
                ? card.target : e.target;
            if (tgt == CardTarget::AllEnemies) out << "全体：";
            out << numberText(e.statusStacks, e.xMultiplier, e.xOffset)
                << " 层" << CardText::statusName(e.status);
            break;
        }
        case EffectKind::EnterStance:
            out << "进入" << CardText::stanceName(e.stance);
            break;
        case EffectKind::ExitStance:
            out << "退出姿态，+2 能量";
            break;
        case EffectKind::GainMantra:
            out << "获得 " << e.amount << " 层真言";
            break;
        case EffectKind::DamageThenBlockEqual:
            out << "造成 " << e.amount << " 伤害，获得等量护甲";
            break;
        case EffectKind::DamageWithMantra:
            out << "造成 " << e.amount << " 伤害 + 累计真言";
            break;
        case EffectKind::ExtraTurn:
            out << "结束本回合，获得一个额外回合";
            break;
        case EffectKind::QueueDeath:
            out << "下回合死亡";
            break;
        case EffectKind::AddPower:
            out << "获得持续能力";
            break;
        case EffectKind::Heal:
            out << "回复 " << e.amount << " 生命";
            break;
        case EffectKind::LoseHealth:
            out << "失去 " << e.amount << " 生命";
            break;
        case EffectKind::DelayEnergy:
            out << "下回合获得 " << e.amount << " 点能量";
            break;
        case EffectKind::DelayDraw:
            out << "下回合抽 " << e.amount << " 张牌";
            break;
        case EffectKind::BoostNextSlash:
            out << "本回合下一张斩击牌伤害 ×1.5";
            break;
        case EffectKind::ApplyBurn:
            out << "给予 " << numberText(e.amount, e.xMultiplier, e.xOffset)
                << " 层灼烧";
            break;
        case EffectKind::ApplyDust:
            out << "给予 " << numberText(e.amount, e.xMultiplier, e.xOffset)
                << " 层粉尘";
            break;
        case EffectKind::DetonateDust:
            out << "引爆所有敌人的粉尘（每层 2 点伤害，并转为灼烧）";
            break;
        case EffectKind::DetonateBurnAndDust:
            out << "引爆目标的灼烧与粉尘（灼烧每层 1 点、粉尘每层 2 点，并清除）";
            break;
        case EffectKind::RejectWithHand:
            out << "本回合每次对此敌人造成伤害，获得 " << e.amount << " 点护甲";
            break;
        case EffectKind::BoostNextAttack:
            out << "下一张攻击牌每段伤害 +" << e.amount;
            break;
    }

    return prefix + out.str();
}

}  // namespace

namespace CardText {

std::string typeName(CardType type) {
    switch (type) {
        case CardType::Attack: return "攻击";
        case CardType::Skill: return "技能";
        case CardType::Power: return "能力";
    }
    return "未知";
}

std::string stanceName(StanceKind stance) {
    switch (stance) {
        case StanceKind::Calm: return "平静";
        case StanceKind::Wrath: return "愤怒";
        case StanceKind::Divinity: return "神格";
        default: return "无";
    }
}

std::string statusName(StatusKind status) {
    switch (status) {
        case StatusKind::Vulnerable: return "易伤";
        case StatusKind::Weak: return "虚弱";
        case StatusKind::Strength: return "力量";
        case StatusKind::Dexterity: return "敏捷";
        case StatusKind::Poison: return "中毒";
        case StatusKind::Burn: return "灼烧";
        case StatusKind::Dust: return "粉尘";
        case StatusKind::Intangible: return "无实体";
        case StatusKind::PlatedArmor: return "覆甲";
    }
    return "状态";
}

bool needsTarget(const Card& card) {
    if (card.target == CardTarget::SingleEnemy) return true;

    for (const auto& e : card.effects) {
        const CardTarget target = (e.target == CardTarget::None) ? card.target : e.target;
        if (target == CardTarget::SingleEnemy) return true;
        if (e.condition == EffectCondition::TargetIntentAttack ||
            e.condition == EffectCondition::TargetIntentNotAttack ||
            e.condition == EffectCondition::TargetHealthAtLeastPercent) {
            return true;
        }
    }

    // 老格式：只有 damage/block 字段的牌，伤害牌默认单体。
    if (card.effects.empty() && card.damage > 0) return true;
    return false;
}

std::string describe(const Card& card) {
    if (!card.description.empty()) return card.description;

    std::ostringstream out;
    if (card.effects.empty()) {
        if (card.damage > 0) out << "造成 " << card.damage << " 伤害";
        if (card.block > 0) {
            if (out.tellp() > 0) out << "\n";
            out << "获得 " << card.block << " 护甲";
        }
        return out.str();
    }

    bool first = true;
    for (const auto& e : card.effects) {
        if (!first) out << "\n";
        first = false;
        out << describeEffect(card, e);
    }
    if (card.retain) out << "\n保留";
    if (card.exhaust) out << "\n消耗";
    if (card.ethereal) out << "\n虚无";
    if (card.innate) out << "\n固有";
    return out.str();
}

}  // namespace CardText
