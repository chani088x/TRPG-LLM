#include "combat_state.hpp"

#include "tier_mapper.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

int parse_int_or_default(const std::string& value, int fallback) {
    if (value.empty()) {
        return fallback;
    }
    try {
        return std::stoi(value);
    } catch (const std::exception&) {
        return fallback;
    }
}

int node_int_attribute(const GraphNode& node, const std::string& key, int fallback) {
    const auto it = node.attributes.find(key);
    if (it == node.attributes.end()) {
        return fallback;
    }
    return parse_int_or_default(it->second, fallback);
}

std::string node_string_attribute(const GraphNode& node,
                                  const std::string& key,
                                  const std::string& fallback) {
    const auto it = node.attributes.find(key);
    if (it == node.attributes.end() || it->second.empty()) {
        return fallback;
    }
    return it->second;
}

}  // namespace

PlayerCombatState build_player_combat_state(const KnowledgeGraph& graph, const std::string& player_id) {
    PlayerCombatState state;
    state.player_id = player_id;
    state.name = player_id;
    state.level = 1;
    state.max_hp = 100;
    state.current_hp = 100;
    state.attack = 12;
    state.defense = 8;
    state.accuracy = 80;
    state.mana = 20;
    state.speed = 10;

    const auto node = graph.get_node(player_id);
    if (!node.has_value()) {
        return state;
    }

    state.name = node_string_attribute(*node, "name", state.name);
    state.level = std::max(1, node_int_attribute(*node, "level", state.level));
    state.max_hp = std::max(1, node_int_attribute(*node, "max_hp", node_int_attribute(*node, "hp", state.max_hp)));
    state.current_hp = std::clamp(node_int_attribute(*node, "current_hp", node_int_attribute(*node, "hp", state.max_hp)),
                                  0,
                                  state.max_hp);
    state.attack = std::max(1, node_int_attribute(*node, "attack", 10 + state.level * 2));
    state.defense = std::max(0, node_int_attribute(*node, "defense", 7 + state.level));
    state.accuracy = std::clamp(node_int_attribute(*node, "accuracy", 75 + state.level * 2), 1, 100);
    state.mana = std::max(0, node_int_attribute(*node, "mana", 15 + state.level * 3));
    state.speed = std::max(1, node_int_attribute(*node, "speed", 10 + state.level));
    return state;
}

PlayerCombatState build_player_combat_state(const PlayerState& player_state) {
    PlayerCombatState state;
    state.player_id = player_state.id;
    state.name = player_state.name;
    state.level = player_state.level;
    state.max_hp = player_state.max_hp;
    state.current_hp = player_state.current_hp;
    state.attack = player_state.attack;
    state.defense = player_state.defense;
    state.accuracy = player_state.accuracy;
    state.mana = player_state.mana;
    state.speed = player_state.speed;
    return state;
}
