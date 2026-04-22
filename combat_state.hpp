#pragma once

#include "game_state.hpp"
#include "knowledge_graph.hpp"
#include "models.hpp"
#include "tier_mapper.hpp"

#include <string>

PlayerCombatState build_player_combat_state(const KnowledgeGraph& graph, const std::string& player_id);
PlayerCombatState build_player_combat_state(const PlayerState& player_state);
