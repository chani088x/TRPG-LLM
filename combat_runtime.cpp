#include "combat_runtime.hpp"

#include "logging.hpp"

#include <algorithm>
#include <stdexcept>

CombatState CombatRuntime::start(const PlayerState& player_state, const RuntimeCombatSetup& setup) const {
    CombatState state;
    state.setup = setup;
    state.player.id = player_state.id;
    state.player.name = player_state.name;
    state.player.max_hp = player_state.max_hp;
    state.player.current_hp = player_state.current_hp;
    state.player.attack = player_state.attack;
    state.player.defense = player_state.defense;
    state.player.accuracy = player_state.accuracy;
    state.player.mana = player_state.mana;
    state.player.speed = player_state.speed;

    state.monster.id = setup.encounter.primary_monster.id;
    state.monster.name = setup.encounter.primary_monster.monster_name;
    state.monster.max_hp = setup.enemy_stats.max_hp;
    state.monster.current_hp = setup.enemy_stats.max_hp;
    state.monster.attack = setup.enemy_stats.attack;
    state.monster.defense = setup.enemy_stats.defense;
    state.monster.accuracy = setup.enemy_stats.accuracy;
    state.monster.mana = 0;
    state.monster.speed = setup.enemy_stats.speed;

    for (const ResolvedSkillSpec& skill : setup.enemy_skills) {
        MonsterSkillRuntime runtime_skill;
        runtime_skill.skill = skill;
        runtime_skill.cooldown_remaining = 0;
        state.monster_skills.push_back(std::move(runtime_skill));
    }

    state.round_log = {"전투 런타임 준비 완료: " + state.monster.name};
    app_logging::info("CombatRuntime prepared encounter '" + state.monster.name + "'");
    return state;
}

CombatState CombatRuntime::resolve_player_command(const CombatState& state, const CombatCommand& command) const {
    (void)state;
    (void)command;
    throw std::logic_error("NotImplementedError: turn-based combat resolution is owned by the combat engine workstream.");
}

void CombatRuntime::apply_outcome(GameState& game_state, const CombatState& combat_state) const {
    game_state.player.current_hp = std::clamp(combat_state.player.current_hp, 0, game_state.player.max_hp);
    game_state.player.mana = std::max(0, combat_state.player.mana);
    game_state.pending_encounter.reset();

    game_state.graph.add_or_update_node(NodeType::Player,
                                        game_state.player.id,
                                        {
                                            {"name", game_state.player.name},
                                            {"hp", std::to_string(game_state.player.current_hp)},
                                            {"max_hp", std::to_string(game_state.player.max_hp)},
                                            {"current_hp", std::to_string(game_state.player.current_hp)},
                                            {"level", std::to_string(game_state.player.level)},
                                            {"attack", std::to_string(game_state.player.attack)},
                                            {"defense", std::to_string(game_state.player.defense)},
                                            {"accuracy", std::to_string(game_state.player.accuracy)},
                                            {"mana", std::to_string(game_state.player.mana)},
                                            {"speed", std::to_string(game_state.player.speed)}
                                        });

    const std::string monster_id = combat_state.setup.encounter.primary_monster.id;
    if (game_state.graph.has_node(monster_id)) {
        game_state.graph.add_or_update_node(NodeType::Monster,
                                            monster_id,
                                            {
                                                {"status", combat_state.outcome.empty() ? "정의됨" : combat_state.outcome}
                                            });
    }

    if (combat_state.outcome == "monster_victory") {
        game_state.session.game_completed = true;
    }
}
