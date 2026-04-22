#pragma once

#include "game_state.hpp"
#include "models.hpp"

#include <optional>
#include <string>

RuntimeCombatSetup resolve_runtime_combat_setup(const EncounterDefinition& encounter,
                                                const PlayerState& player_state,
                                                int act_index);

std::optional<RuntimeCombatSetup> build_runtime_combat_setup(const GeneratedEvent& generated_event,
                                                             const PlayerState& player_state,
                                                             int act_index,
                                                             const std::string& location_name);

std::string summarize_skill_ids(const MonsterDefinition& monster);
std::string summarize_skill_names(const MonsterDefinition& monster);
std::string summarize_skill_categories(const MonsterDefinition& monster);
