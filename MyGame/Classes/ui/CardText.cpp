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

std::string conditionSuffix(EffectCondition condition) {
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
        default:
            return "";
    }
}

std::string describeEffect(const Card& card, const EffectSpec& e) {
    std::ostringstream out;
    const std::string prefix = conditionSuffix(e.condition);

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
        case EffectKind::ApplyStatus:
            if (card.target == CardTarget::AllEnemies) out << "全体：";
            out << e.statusStacks << " 层" << CardText::statusName(e.status);
            break;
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
    }
    return "状态";
}

bool needsTarget(const Card& card) {
    if (card.target == CardTarget::SingleEnemy) return true;

    for (const auto& e : card.effects) {
        const CardTarget target = (e.target == CardTarget::None) ? card.target : e.target;
        if (target == CardTarget::SingleEnemy) return true;
        if (e.condition == EffectCondition::TargetIntentAttack ||
            e.condition == EffectCondition::TargetIntentNotAttack) {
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
    return out.str();
}

}  // namespace CardText
