#include "event_applier.hpp"

#include "combat_state.hpp"
#include "logging.hpp"
#include "model_serialization.hpp"

#include <utility>

namespace {

std::string dump_string_list(const std::vector<std::string>& values) {
    simple_json::Value::Array array;
    for (const std::string& value : values) {
        array.emplace_back(value);
    }
    return simple_json::Value(array).dump();
}

}  // namespace

simple_json::Value AppliedEventResult::to_dict() const {
    simple_json::Value::Object object;
    object["turn"] = turn;
    object["roll"] = roll;
    object["checkpoint"] = checkpoint;
    object["location_changed"] = location_changed;
    object["previous_location_id"] = previous_location_id;
    object["current_location_id"] = current_location_id;
    object["current_location_name"] = current_location_name;

    simple_json::Value::Array granted_items;
    for (const std::string& item_id : granted_item_ids) {
        granted_items.emplace_back(item_id);
    }
    object["granted_item_ids"] = granted_items;

    simple_json::Value::Array opened_objectives;
    for (const std::string& id : opened_objective_ids) {
        opened_objectives.emplace_back(id);
    }
    object["opened_objective_ids"] = opened_objectives;

    simple_json::Value::Array completed_objectives;
    for (const std::string& id : completed_objective_ids) {
        completed_objectives.emplace_back(id);
    }
    object["completed_objective_ids"] = completed_objectives;
    object["primary_objective_id"] = primary_objective_id;
    object["primary_objective_title"] = primary_objective_title;
    object["primary_objective_description"] = primary_objective_description;
    object["quest_update_summary"] = quest_update_summary;

    if (encounter.has_value()) {
        object["encounter"] = runtime_combat_setup_to_dict(*encounter);
    } else {
        object["encounter"] = simple_json::Value();
    }
    return object;
}

AppliedEventResult EventApplier::apply(GameState& state, const GeneratedEvent& generated_event) const {
    AppliedEventResult result;
    result.turn = generated_event.event.turn;
    result.roll = generated_event.event.roll;
    result.checkpoint = generated_event.event.is_checkpoint;
    result.previous_location_id = state.current_location_id;

    state.session.current_turn = generated_event.event.turn;

    state.current_location_id = maybe_transition_location(state, generated_event);
    result.current_location_id = state.current_location_id;
    result.location_changed = result.previous_location_id != result.current_location_id;

    project_event_to_graph(state, generated_event, state.current_location_id, result.granted_item_ids);

    result.current_location_name = resolve_location_name(state.graph, state.current_location_id);
    state.story_state.register_event(generated_event, result.current_location_name);
    const QuestUpdate quest_update =
        state.quest_state.register_event(generated_event, result.current_location_name, state.story_state);
    state.event_history.push_back(generated_event);
    state.pending_encounter = build_runtime_combat_setup(generated_event,
                                                         state.player,
                                                         state.story_state.current_act(),
                                                         result.current_location_name);
    result.encounter = state.pending_encounter;
    result.opened_objective_ids = quest_update.opened_objective_ids;
    result.completed_objective_ids = quest_update.completed_objective_ids;
    result.primary_objective_id = state.quest_state.primary_objective_id();
    result.primary_objective_title = state.quest_state.primary_objective_title();
    result.primary_objective_description = state.quest_state.primary_objective_description();
    result.quest_update_summary = quest_update.summary;
    state.session.boss_ready =
        state.quest_state.finale_ready() ||
        (state.story_state.current_act() >= state.story_state.total_acts() &&
         state.story_state.completed_checkpoints() >= state.story_state.total_acts());

    app_logging::info("Applied event for turn " + std::to_string(result.turn) +
                      " at location '" + result.current_location_name + "'");
    return result;
}

std::string EventApplier::resolve_location_name(const KnowledgeGraph& graph,
                                                const std::string& location_id) const {
    const auto node = graph.get_node(location_id);
    if (!node.has_value()) {
        return location_id;
    }
    const auto it = node->attributes.find("name");
    if (it == node->attributes.end() || it->second.empty()) {
        return location_id;
    }
    return it->second;
}

std::string EventApplier::maybe_transition_location(GameState& state,
                                                    const GeneratedEvent& generated_event) const {
    if (generated_event.event.subtype != "discovery" &&
        generated_event.event.subtype != "rest" &&
        generated_event.event.subtype != "treasure") {
        return state.current_location_id;
    }

    const std::string new_location_id = "location_turn_" + std::to_string(generated_event.event.turn);
    state.graph.add_or_update_node(NodeType::Location,
                                   new_location_id,
                                   {
                                       {"name", generated_event.event.title},
                                       {"biome", generated_event.event.subtype}
                                   });
    if (!state.graph.has_node(state.player.id)) {
        sync_player_node(state);
    }
    state.graph.add_edge(state.player.id, new_location_id, "visited");
    return new_location_id;
}

void EventApplier::sync_player_node(GameState& state) const {
    state.graph.add_or_update_node(NodeType::Player,
                                   state.player.id,
                                   {
                                       {"name", state.player.name},
                                       {"hp", std::to_string(state.player.current_hp)},
                                       {"max_hp", std::to_string(state.player.max_hp)},
                                       {"current_hp", std::to_string(state.player.current_hp)},
                                       {"level", std::to_string(state.player.level)},
                                       {"attack", std::to_string(state.player.attack)},
                                       {"defense", std::to_string(state.player.defense)},
                                       {"accuracy", std::to_string(state.player.accuracy)},
                                       {"mana", std::to_string(state.player.mana)},
                                       {"speed", std::to_string(state.player.speed)}
                                   });
}

void EventApplier::add_effect_node(KnowledgeGraph& graph,
                                   const std::string& item_id,
                                   const ItemData& item,
                                   int turn,
                                   int index) const {
    const std::string effect_id = "effect_turn_" + std::to_string(turn) + "_" + std::to_string(index);
    graph.add_or_update_node(NodeType::Effect,
                             effect_id,
                             {
                                 {"stat", item.effect.stat},
                                 {"source_item_name", item.name},
                                 {"effect_application", item.effect.application},
                                 {"effect_stat", item.effect.stat},
                                 {"delta", std::to_string(item.effect.delta)},
                                 {"duration_turns", std::to_string(item.effect.duration_turns)},
                                 {"summary", item.effect.summary}
                             });
    graph.add_edge(item_id, effect_id, "has_effect");
}

void EventApplier::project_event_to_graph(GameState& state,
                                          const GeneratedEvent& generated_event,
                                          const std::string& location_id,
                                          std::vector<std::string>& granted_item_ids) const {
    sync_player_node(state);

    for (std::size_t index = 0; index < generated_event.items.size(); ++index) {
        const ItemData& item = generated_event.items[index];
        const std::string item_id =
            "item_turn_" + std::to_string(generated_event.event.turn) + "_" + std::to_string(index + 1);

        InventoryEntry entry;
        entry.instance_id = item_id;
        entry.item = item;
        state.inventory.items.push_back(entry);
        granted_item_ids.push_back(item_id);

        state.graph.add_or_update_node(NodeType::Item,
                                       item_id,
                                       {
                                           {"name", item.name},
                                           {"type", item.type},
                                           {"rarity", item.rarity},
                                           {"effect_application", item.effect.application},
                                           {"effect_stat", item.effect.stat},
                                           {"effect_delta", std::to_string(item.effect.delta)},
                                           {"effect_duration_turns", std::to_string(item.effect.duration_turns)},
                                           {"effect_summary", item.effect.summary}
                                       });
        state.graph.add_edge(state.player.id, item_id, "has");
        state.graph.add_edge(item_id, location_id, "found_in");
        add_effect_node(state.graph,
                        item_id,
                        item,
                        generated_event.event.turn,
                        static_cast<int>(index + 1));
    }

    if (generated_event.encounter.has_value()) {
        const MonsterDefinition& monster = generated_event.encounter->primary_monster;
        const std::string monster_id =
            monster.id.empty() ? "monster_turn_" + std::to_string(generated_event.event.turn) : monster.id;
        state.graph.add_or_update_node(NodeType::Monster,
                                       monster_id,
                                       {
                                           {"name", monster.monster_name},
                                           {"monster_type", monster.monster_type},
                                           {"role", monster.role},
                                           {"content_rarity", monster.content_rarity},
                                           {"threat_level", monster.threat_level},
                                           {"hp_tier", monster.hp_tier},
                                           {"attack_tier", monster.attack_tier},
                                           {"defense_tier", monster.defense_tier},
                                           {"speed_tier", monster.speed_tier},
                                           {"weakness_tags", dump_string_list(monster.weakness_tags)},
                                           {"resistance_tags", dump_string_list(monster.resistance_tags)},
                                           {"encounter_tags", dump_string_list(generated_event.encounter->encounter_tags)},
                                           {"terrain_tags", dump_string_list(generated_event.encounter->terrain_tags)},
                                           {"skill_ids", summarize_skill_ids(monster)},
                                           {"skill_names", summarize_skill_names(monster)},
                                           {"skill_categories", summarize_skill_categories(monster)},
                                           {"flavor_description", monster.flavor_description},
                                           {"intro_line", monster.intro_line},
                                           {"status", "정의됨"}
                                       });
        state.graph.add_edge(monster_id, location_id, "found_in");
        if (!granted_item_ids.empty() && state.graph.has_node(granted_item_ids.front())) {
            state.graph.add_edge(monster_id, granted_item_ids.front(), "drops");
        }
    }
}
