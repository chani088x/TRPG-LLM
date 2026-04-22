#include "tier_mapper.hpp"

#include <algorithm>
#include <map>
#include <sstream>

namespace {

const std::map<std::string, int>& hp_tier_values() {
    static const std::map<std::string, int> values {
        {"very_low", 24},
        {"low", 36},
        {"medium", 52},
        {"high", 72},
        {"very_high", 96}
    };
    return values;
}

const std::map<std::string, int>& attack_tier_values() {
    static const std::map<std::string, int> values {
        {"very_low", 6},
        {"low", 9},
        {"medium", 12},
        {"high", 16},
        {"very_high", 20}
    };
    return values;
}

const std::map<std::string, int>& defense_tier_values() {
    static const std::map<std::string, int> values {
        {"very_low", 2},
        {"low", 4},
        {"medium", 7},
        {"high", 10},
        {"very_high", 14}
    };
    return values;
}

const std::map<std::string, int>& speed_tier_values() {
    static const std::map<std::string, int> values {
        {"very_low", 6},
        {"low", 8},
        {"medium", 10},
        {"high", 13},
        {"very_high", 16}
    };
    return values;
}

const std::map<std::string, int>& power_tier_values() {
    static const std::map<std::string, int> values {
        {"none", 0},
        {"very_low", 4},
        {"low", 7},
        {"medium", 11},
        {"high", 15},
        {"very_high", 20}
    };
    return values;
}

const std::map<std::string, int>& cooldown_tier_values() {
    static const std::map<std::string, int> values {
        {"immediate", 0},
        {"short", 2},
        {"medium", 4},
        {"long", 6},
        {"very_long", 8}
    };
    return values;
}

const std::map<std::string, double>& threat_multipliers() {
    static const std::map<std::string, double> values {
        {"trash", 0.75},
        {"normal", 1.0},
        {"elite", 1.3},
        {"mini_boss", 1.7},
        {"boss", 2.2}
    };
    return values;
}

int tier_value_or(const std::map<std::string, int>& values, const std::string& key, int fallback) {
    const auto it = values.find(key);
    if (it == values.end()) {
        return fallback;
    }
    return it->second;
}

double threat_multiplier_or(const std::string& key) {
    const auto it = threat_multipliers().find(key);
    if (it == threat_multipliers().end()) {
        return 1.0;
    }
    return it->second;
}

CombatBalanceProfile make_balance_profile(const PlayerState& player_state, int act_index) {
    CombatBalanceProfile profile;
    profile.act_index = std::max(1, act_index);
    profile.player_level = std::max(1, player_state.level);
    profile.hp_scalar = 1.0 + static_cast<double>(profile.act_index - 1) * 0.15;
    profile.damage_scalar = 1.0 + static_cast<double>(profile.act_index - 1) * 0.10;
    profile.defense_scalar = 1.0 + static_cast<double>(profile.act_index - 1) * 0.08;
    profile.speed_scalar = 1.0 + static_cast<double>(profile.act_index - 1) * 0.05;
    return profile;
}

}  // namespace

RuntimeCombatSetup resolve_runtime_combat_setup(const EncounterDefinition& encounter,
                                                const PlayerState& player_state,
                                                int act_index) {
    RuntimeCombatSetup setup;
    setup.encounter = encounter;
    setup.balance_profile = make_balance_profile(player_state, act_index);

    const MonsterDefinition& monster = setup.encounter.primary_monster;
    const double threat_multiplier = threat_multiplier_or(monster.threat_level);

    setup.enemy_stats.max_hp = static_cast<int>(
        tier_value_or(hp_tier_values(), monster.hp_tier, 52) *
        threat_multiplier *
        setup.balance_profile.hp_scalar);
    setup.enemy_stats.attack = static_cast<int>(
        tier_value_or(attack_tier_values(), monster.attack_tier, 12) *
        threat_multiplier *
        setup.balance_profile.damage_scalar);
    setup.enemy_stats.defense = static_cast<int>(
        tier_value_or(defense_tier_values(), monster.defense_tier, 7) *
        threat_multiplier *
        setup.balance_profile.defense_scalar);
    setup.enemy_stats.speed = static_cast<int>(
        tier_value_or(speed_tier_values(), monster.speed_tier, 10) *
        setup.balance_profile.speed_scalar);
    setup.enemy_stats.accuracy = std::clamp(65 + setup.balance_profile.act_index * 3 +
                                            static_cast<int>(threat_multiplier * 5.0),
                                            55,
                                            95);

    for (const SkillDefinition& definition : monster.skills) {
        ResolvedSkillSpec resolved;
        resolved.definition = definition;
        resolved.power_value = tier_value_or(power_tier_values(), definition.power_tier, 0);
        resolved.cooldown_rounds = tier_value_or(cooldown_tier_values(), definition.cooldown_tier, 4);
        setup.enemy_skills.push_back(std::move(resolved));
    }

    return setup;
}

std::optional<RuntimeCombatSetup> build_runtime_combat_setup(const GeneratedEvent& generated_event,
                                                             const PlayerState& player_state,
                                                             int act_index,
                                                             const std::string& location_name) {
    if (!generated_event.encounter.has_value()) {
        return std::nullopt;
    }

    EncounterDefinition encounter = *generated_event.encounter;
    encounter.turn = generated_event.event.turn;
    encounter.is_checkpoint = generated_event.event.is_checkpoint;
    if (encounter.encounter_id.empty()) {
        encounter.encounter_id = "encounter_turn_" + std::to_string(generated_event.event.turn);
    }
    if (encounter.battle_hook.empty()) {
        encounter.battle_hook = generated_event.event.description;
    }
    if (encounter.encounter_summary.empty()) {
        encounter.encounter_summary = location_name + "에서 벌어진 적 조우";
    }
    return resolve_runtime_combat_setup(encounter, player_state, act_index);
}

std::string summarize_skill_ids(const MonsterDefinition& monster) {
    std::ostringstream out;
    for (std::size_t index = 0; index < monster.skills.size(); ++index) {
        if (index > 0) {
            out << ',';
        }
        out << monster.skills[index].id;
    }
    return out.str();
}

std::string summarize_skill_names(const MonsterDefinition& monster) {
    std::ostringstream out;
    for (std::size_t index = 0; index < monster.skills.size(); ++index) {
        if (index > 0) {
            out << ", ";
        }
        out << monster.skills[index].name;
    }
    return out.str();
}

std::string summarize_skill_categories(const MonsterDefinition& monster) {
    std::ostringstream out;
    for (std::size_t index = 0; index < monster.skills.size(); ++index) {
        if (index > 0) {
            out << ", ";
        }
        out << monster.skills[index].category;
    }
    return out.str();
}
