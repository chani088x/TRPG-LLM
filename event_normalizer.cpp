#include "event_normalizer.hpp"

#include <cctype>
#include <string>

namespace {

std::string to_lower_ascii(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

bool is_blankish(const std::string& value) {
    return value.empty() || value == "none" || value == "na" || value == "n/a" ||
           value == "null" || value == "empty";
}

}  // namespace

std::string normalize_category(std::string value) {
    value = to_lower_ascii(value);
    if (value == "combat" || value == "battle" || value == "fight" || value == "monster") {
        return "combat";
    }
    if (value == "non_combat" || value == "noncombat" || value == "discovery" ||
        value == "event" || value == "social") {
        return "non_combat";
    }
    return value;
}

std::string normalize_subtype(std::string value) {
    value = to_lower_ascii(value);
    if (value == "milestone" || value == "clue" || value == "hint" ||
        value == "exploration" || value == "investigation" || value == "search" ||
        value == "environment" || value == "environmental" || value == "trail" ||
        value == "omen") {
        return "discovery";
    }
    if (value == "social" || value == "character") {
        return "npc";
    }
    if (value == "hazard") {
        return "trap";
    }
    if (value == "safe" || value == "camp") {
        return "rest";
    }
    if (value == "loot" || value == "reward") {
        return "treasure";
    }
    if (value == "enemy" || value == "battle") {
        return "monster";
    }
    return value;
}

std::string normalize_item_type(std::string value) {
    value = to_lower_ascii(value);
    if (value == "material" || value == "artifact" || value == "relic" || value == "tool" ||
        value == "clue" || value == "quest_item" || value == "questitem" ||
        value == "key_item" || value == "keyitem" || value == "document" ||
        value == "evidence" || value == "fragment") {
        return "key";
    }
    if (value == "accessory" || value == "amulet" || value == "trinket" || value == "shield") {
        return "armor";
    }
    if (value == "potion" || value == "healing") {
        return "consumable";
    }
    return value;
}

std::string normalize_rarity(std::string value) {
    value = to_lower_ascii(value);
    if (value == "normal") {
        return "common";
    }
    if (value == "epic" || value == "legendary" || value == "unique") {
        return "rare";
    }
    return value;
}

std::string normalize_application(std::string value,
                                  const std::string& item_type,
                                  const std::string& stat,
                                  int delta) {
    value = to_lower_ascii(value);
    const std::string normalized_item_type = normalize_item_type(item_type);
    const std::string normalized_stat = normalize_stat(stat);

    if (value == "heal" || value == "recovery") {
        return "instant";
    }
    if (value == "buff") {
        return "temporary";
    }
    if (value == "equip" || value == "passive" || value == "navigation") {
        return "persistent";
    }
    if (value == "quest" || value == "story") {
        return "progression";
    }

    if (!is_blankish(value)) {
        return value;
    }

    if (normalized_item_type == "key" || normalized_stat == "progress") {
        return "progression";
    }
    if (normalized_item_type == "weapon" || normalized_item_type == "armor") {
        return "persistent";
    }
    if (normalized_item_type == "consumable") {
        return "instant";
    }
    if (normalized_stat == "none") {
        return "persistent";
    }
    if (delta != 0) {
        return "instant";
    }
    return "persistent";
}

std::string normalize_stat(std::string value) {
    value = to_lower_ascii(value);
    if (value == "health") {
        return "hp";
    }
    if (value == "atk") {
        return "attack";
    }
    if (value == "def") {
        return "defense";
    }
    if (value == "hit" || value == "aim") {
        return "accuracy";
    }
    if (value == "mp") {
        return "mana";
    }
    if (value == "story") {
        return "progress";
    }
    return value;
}

std::string normalize_role(std::string value) {
    value = to_lower_ascii(value);
    if (value == "rogue" || value == "assassin") {
        return "skirmisher";
    }
    if (value == "tank") {
        return "brute";
    }
    if (value == "mage") {
        return "caster";
    }
    if (value == "support") {
        return "controller";
    }
    return value;
}

std::string normalize_temperament(std::string value) {
    value = to_lower_ascii(value);
    if (value == "careful" || value == "wary") {
        return "guarded";
    }
    if (value == "smart") {
        return "cunning";
    }
    if (value == "berserk") {
        return "frenzied";
    }
    return value;
}

std::string normalize_skill_kind(std::string value) {
    value = to_lower_ascii(value);
    if (value == "attack" || value == "slash") {
        return "strike";
    }
    if (value == "self_buff") {
        return "buff";
    }
    return value;
}

std::string normalize_skill_target(std::string value) {
    value = to_lower_ascii(value);
    if (value == "enemy") {
        return "player";
    }
    return value;
}
