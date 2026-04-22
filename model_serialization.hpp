#pragma once

#include "models.hpp"
#include "simple_json.hpp"

#include <optional>

simple_json::Value effect_data_to_dict(const EffectData& effect);
EffectData effect_data_from_dict(const simple_json::Value& value);

simple_json::Value item_data_to_dict(const ItemData& item);
ItemData item_data_from_dict(const simple_json::Value& value);

simple_json::Value event_data_to_dict(const EventData& event);
EventData event_data_from_dict(const simple_json::Value& value);

simple_json::Value scene_line_to_dict(const SceneLine& line);
SceneLine scene_line_from_dict(const simple_json::Value& value);

simple_json::Value response_option_to_dict(const ResponseOption& option);
ResponseOption response_option_from_dict(const simple_json::Value& value);

simple_json::Value skill_definition_to_dict(const SkillDefinition& skill);
SkillDefinition skill_definition_from_dict(const simple_json::Value& value);

simple_json::Value monster_definition_to_dict(const MonsterDefinition& monster);
MonsterDefinition monster_definition_from_dict(const simple_json::Value& value);

simple_json::Value encounter_definition_to_dict(const EncounterDefinition& encounter);
EncounterDefinition encounter_definition_from_dict(const simple_json::Value& value);

simple_json::Value combat_balance_profile_to_dict(const CombatBalanceProfile& profile);
CombatBalanceProfile combat_balance_profile_from_dict(const simple_json::Value& value);

simple_json::Value resolved_stat_block_to_dict(const ResolvedStatBlock& stats);
ResolvedStatBlock resolved_stat_block_from_dict(const simple_json::Value& value);

simple_json::Value resolved_skill_spec_to_dict(const ResolvedSkillSpec& spec);
ResolvedSkillSpec resolved_skill_spec_from_dict(const simple_json::Value& value);

simple_json::Value runtime_combat_setup_to_dict(const RuntimeCombatSetup& setup);
RuntimeCombatSetup runtime_combat_setup_from_dict(const simple_json::Value& value);

simple_json::Value generated_event_to_dict(const GeneratedEvent& event);
GeneratedEvent generated_event_from_dict(const simple_json::Value& value);
