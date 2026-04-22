#include "combat_definition_validator.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace {

const std::set<std::string>& valid_roles() {
    static const std::set<std::string> values {"brute", "skirmisher", "caster", "controller", "support"};
    return values;
}

const std::set<std::string>& valid_rarity_values() {
    static const std::set<std::string> values {"common", "uncommon", "rare"};
    return values;
}

const std::set<std::string>& valid_threat_levels() {
    static const std::set<std::string> values {"trash", "normal", "elite", "mini_boss", "boss"};
    return values;
}

const std::set<std::string>& valid_tiers() {
    static const std::set<std::string> values {"very_low", "low", "medium", "high", "very_high"};
    return values;
}

const std::set<std::string>& valid_power_tiers() {
    static const std::set<std::string> values {"none", "very_low", "low", "medium", "high", "very_high"};
    return values;
}

const std::set<std::string>& valid_cooldown_tiers() {
    static const std::set<std::string> values {"immediate", "short", "medium", "long", "very_long"};
    return values;
}

const std::set<std::string>& valid_categories() {
    static const std::set<std::string> values {"attack", "buff", "debuff", "utility", "special"};
    return values;
}

const std::set<std::string>& valid_targeting() {
    static const std::set<std::string> values {"single", "multi", "self", "all_enemies", "all_allies"};
    return values;
}

const std::set<std::string>& valid_effect_types() {
    static const std::set<std::string> values {
        "none",
        "bleed",
        "poison",
        "burn",
        "slow",
        "weaken_attack",
        "weaken_defense",
        "guard_break",
        "mark",
        "shield",
        "heal",
        "reposition",
        "stun",
        "summon"
    };
    return values;
}

void require_enum(const std::string& value,
                  const std::set<std::string>& allowed,
                  const std::string& field_name) {
    if (allowed.find(value) == allowed.end()) {
        throw std::runtime_error("Invalid enum value for " + field_name + ": " + value);
    }
}

template <typename T>
void unique_preserve_order(std::vector<T>& values) {
    std::vector<T> unique;
    for (const T& value : values) {
        if (std::find(unique.begin(), unique.end(), value) == unique.end()) {
            unique.push_back(value);
        }
    }
    values = std::move(unique);
}

}  // namespace

CombatDefinitionValidationResult CombatDefinitionValidator::validate_and_repair(EncounterDefinition encounter) const {
    std::vector<std::string> repairs;

    require_enum(encounter.primary_monster.role, valid_roles(), "monster.role");
    require_enum(encounter.primary_monster.content_rarity, valid_rarity_values(), "monster.content_rarity");
    require_enum(encounter.primary_monster.threat_level, valid_threat_levels(), "monster.threat_level");
    require_enum(encounter.primary_monster.hp_tier, valid_tiers(), "monster.hp_tier");
    require_enum(encounter.primary_monster.attack_tier, valid_tiers(), "monster.attack_tier");
    require_enum(encounter.primary_monster.defense_tier, valid_tiers(), "monster.defense_tier");
    require_enum(encounter.primary_monster.speed_tier, valid_tiers(), "monster.speed_tier");

    unique_preserve_order(encounter.encounter_tags);
    unique_preserve_order(encounter.terrain_tags);
    unique_preserve_order(encounter.primary_monster.weakness_tags);
    unique_preserve_order(encounter.primary_monster.resistance_tags);

    if (encounter.primary_monster.threat_level == "boss" &&
        std::find(encounter.encounter_tags.begin(), encounter.encounter_tags.end(), "boss") == encounter.encounter_tags.end()) {
        encounter.encounter_tags.push_back("boss");
        repairs.push_back("boss 위협도와 맞추기 위해 encounter_tags에 'boss'를 추가했습니다.");
    }

    if ((encounter.primary_monster.threat_level == "boss" || encounter.primary_monster.threat_level == "mini_boss") &&
        std::find(encounter.encounter_tags.begin(), encounter.encounter_tags.end(), "solo") == encounter.encounter_tags.end() &&
        std::find(encounter.encounter_tags.begin(), encounter.encounter_tags.end(), "group") == encounter.encounter_tags.end()) {
        encounter.encounter_tags.push_back("solo");
        repairs.push_back("상위 위협도 조우에 기본 encounter_tags 'solo'를 추가했습니다.");
    }

    if (encounter.primary_monster.skills.empty() || encounter.primary_monster.skills.size() > 4) {
        throw std::runtime_error("MonsterDefinition.skills must contain between 1 and 4 entries");
    }

    for (SkillDefinition& skill : encounter.primary_monster.skills) {
        require_enum(skill.category, valid_categories(), "skill.category");
        require_enum(skill.targeting, valid_targeting(), "skill.targeting");
        require_enum(skill.power_tier, valid_power_tiers(), "skill.power_tier");
        require_enum(skill.effect_type, valid_effect_types(), "skill.effect_type");
        require_enum(skill.cooldown_tier, valid_cooldown_tiers(), "skill.cooldown_tier");

        if (skill.category == "attack" && skill.power_tier == "none") {
            skill.power_tier = "medium";
            repairs.push_back("attack 스킬의 power_tier를 'medium'으로 보정했습니다.");
        }
        if ((skill.category == "buff" || skill.category == "utility") && skill.effect_type == "none" &&
            skill.power_tier == "none") {
            skill.effect_type = "shield";
            repairs.push_back("효과가 비어 있는 비공격 스킬에 기본 effect_type 'shield'를 보정했습니다.");
        }
    }

    CombatDefinitionValidationResult result;
    result.encounter = std::move(encounter);
    result.repairs = std::move(repairs);
    return result;
}
