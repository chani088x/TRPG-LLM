#include "combat_definition_normalizer.hpp"

#include <algorithm>
#include <cctype>

namespace {

std::string to_lower_ascii(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

std::string normalize_token(std::string value) {
    value = to_lower_ascii(std::move(value));
    std::replace(value.begin(), value.end(), '-', '_');
    std::replace(value.begin(), value.end(), ' ', '_');
    return value;
}

}  // namespace

std::string normalize_monster_role(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "tank" || value == "juggernaut") {
        return "brute";
    }
    if (value == "assassin" || value == "rogue" || value == "hunter") {
        return "skirmisher";
    }
    if (value == "mage" || value == "sorcerer") {
        return "caster";
    }
    if (value == "support" || value == "commander") {
        return "controller";
    }
    return value;
}

std::string normalize_threat_level(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "weak" || value == "trashmob") {
        return "trash";
    }
    if (value == "standard") {
        return "normal";
    }
    if (value == "champion") {
        return "elite";
    }
    if (value == "miniboss") {
        return "mini_boss";
    }
    return value;
}

std::string normalize_stat_tier(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "tiny" || value == "minimal") {
        return "very_low";
    }
    if (value == "mid" || value == "standard") {
        return "medium";
    }
    if (value == "top") {
        return "very_high";
    }
    return value;
}

std::string normalize_power_tier(std::string value) {
    value = normalize_stat_tier(std::move(value));
    if (value == "zero") {
        return "none";
    }
    return value;
}

std::string normalize_cooldown_tier(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "instant") {
        return "immediate";
    }
    if (value == "fast") {
        return "short";
    }
    if (value == "slow") {
        return "long";
    }
    if (value == "very_slow") {
        return "very_long";
    }
    return value;
}

std::string normalize_skill_category(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "strike" || value == "damage") {
        return "attack";
    }
    if (value == "heal" || value == "support") {
        return "utility";
    }
    return value;
}

std::string normalize_skill_targeting(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "enemy" || value == "single_target") {
        return "single";
    }
    if (value == "aoe" || value == "multiple") {
        return "multi";
    }
    if (value == "party" || value == "allies") {
        return "all_allies";
    }
    if (value == "enemy_team") {
        return "all_enemies";
    }
    return value;
}

std::string normalize_skill_effect_type(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "none" || value.empty()) {
        return "none";
    }
    if (value == "bleeding") {
        return "bleed";
    }
    if (value == "poisoned") {
        return "poison";
    }
    if (value == "def_down" || value == "defense_down") {
        return "weaken_defense";
    }
    if (value == "atk_down" || value == "attack_down") {
        return "weaken_attack";
    }
    if (value == "break_guard") {
        return "guard_break";
    }
    return value;
}

std::string normalize_content_rarity(std::string value) {
    value = normalize_token(std::move(value));
    if (value == "common" || value == "normal") {
        return "common";
    }
    if (value == "uncommon" || value == "notable") {
        return "uncommon";
    }
    if (value == "rare" || value == "unique") {
        return "rare";
    }
    return value;
}

std::string normalize_tag_token(std::string value) {
    return normalize_token(std::move(value));
}
