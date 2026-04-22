#pragma once

#include "game_state.hpp"

#include <string>
#include <vector>

struct CombatCommand {
    std::string actor_id;
    std::string action_type;
    std::string target_id;
    std::string payload_id;
};

struct StatusEffectInstance {
    std::string id;
    std::string name;
    std::string effect_type;
    int remaining_rounds = 0;
};

struct CombatActorState {
    std::string id;
    std::string name;
    int max_hp = 0;
    int current_hp = 0;
    int attack = 0;
    int defense = 0;
    int accuracy = 0;
    int mana = 0;
    int speed = 0;
    bool guarding = false;
    std::vector<StatusEffectInstance> effects;
};

struct MonsterSkillRuntime {
    ResolvedSkillSpec skill;
    int cooldown_remaining = 0;
};

struct CombatState {
    RuntimeCombatSetup setup;
    CombatActorState player;
    CombatActorState monster;
    std::vector<MonsterSkillRuntime> monster_skills;
    int round = 1;
    bool resolved = false;
    std::string outcome;
    std::vector<std::string> round_log;
};

class CombatRuntime {
public:
    CombatState start(const PlayerState& player_state, const RuntimeCombatSetup& setup) const;
    CombatState resolve_player_command(const CombatState& state, const CombatCommand& command) const;
    void apply_outcome(GameState& game_state, const CombatState& combat_state) const;
};
