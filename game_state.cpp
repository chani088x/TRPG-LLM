#include "game_state.hpp"

#include "model_serialization.hpp"

#include <stdexcept>

namespace {

simple_json::Value player_state_to_dict(const PlayerState& player) {
    simple_json::Value::Object object;
    object["id"] = player.id;
    object["name"] = player.name;
    object["level"] = player.level;
    object["max_hp"] = player.max_hp;
    object["current_hp"] = player.current_hp;
    object["attack"] = player.attack;
    object["defense"] = player.defense;
    object["accuracy"] = player.accuracy;
    object["mana"] = player.mana;
    object["speed"] = player.speed;
    return object;
}

PlayerState player_state_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("PlayerState must be an object");
    }

    const auto& object = value.as_object();
    PlayerState player;
    player.id = object.at("id").as_string();
    player.name = object.at("name").as_string();
    player.level = static_cast<int>(object.at("level").as_number());
    player.max_hp = static_cast<int>(object.at("max_hp").as_number());
    player.current_hp = static_cast<int>(object.at("current_hp").as_number());
    player.attack = static_cast<int>(object.at("attack").as_number());
    player.defense = static_cast<int>(object.at("defense").as_number());
    player.accuracy = static_cast<int>(object.at("accuracy").as_number());
    player.mana = static_cast<int>(object.at("mana").as_number());
    player.speed = static_cast<int>(object.at("speed").as_number());
    return player;
}

simple_json::Value inventory_entry_to_dict(const InventoryEntry& entry) {
    simple_json::Value::Object object;
    object["instance_id"] = entry.instance_id;
    object["item"] = item_data_to_dict(entry.item);
    object["equipped"] = entry.equipped;
    object["quantity"] = entry.quantity;
    return object;
}

InventoryEntry inventory_entry_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("InventoryEntry must be an object");
    }

    const auto& object = value.as_object();
    InventoryEntry entry;
    entry.instance_id = object.at("instance_id").as_string();
    entry.item = item_data_from_dict(object.at("item"));
    entry.equipped = object.at("equipped").as_bool();
    entry.quantity = static_cast<int>(object.at("quantity").as_number());
    return entry;
}

simple_json::Value inventory_state_to_dict(const InventoryState& inventory) {
    simple_json::Value::Array items;
    for (const InventoryEntry& entry : inventory.items) {
        items.emplace_back(inventory_entry_to_dict(entry));
    }
    simple_json::Value::Object object;
    object["items"] = items;
    return object;
}

InventoryState inventory_state_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("InventoryState must be an object");
    }

    InventoryState inventory;
    for (const simple_json::Value& item_value : value.as_object().at("items").as_array()) {
        inventory.items.push_back(inventory_entry_from_dict(item_value));
    }
    return inventory;
}

simple_json::Value session_state_to_dict(const SessionState& session) {
    simple_json::Value::Object object;
    object["current_turn"] = session.current_turn;
    object["max_turns"] = session.max_turns;
    object["rng_seed"] = static_cast<int>(session.rng_seed);
    object["boss_ready"] = session.boss_ready;
    object["game_completed"] = session.game_completed;
    return object;
}

SessionState session_state_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("SessionState must be an object");
    }

    const auto& object = value.as_object();
    SessionState session;
    session.current_turn = static_cast<int>(object.at("current_turn").as_number());
    session.max_turns = static_cast<int>(object.at("max_turns").as_number());
    session.rng_seed = static_cast<unsigned int>(object.at("rng_seed").as_number());
    session.boss_ready = object.at("boss_ready").as_bool();
    session.game_completed = object.at("game_completed").as_bool();
    return session;
}

void sync_player_node(GameState& state) {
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

}  // namespace

GameState GameState::create_default(unsigned int rng_seed) {
    GameState state;
    state.player.id = "player_1";
    state.player.name = "방랑자";
    state.current_location_id = "location_start";
    state.story_state = StoryState::create_default();
    state.quest_state = QuestState::create_default(state.story_state);
    state.session.rng_seed = rng_seed;

    sync_player_node(state);
    state.graph.add_or_update_node(NodeType::Location,
                                   state.current_location_id,
                                   {
                                       {"name", "망각의 갈림길"},
                                       {"biome", "폐허"}
                                   });
    state.graph.add_edge(state.player.id, state.current_location_id, "visited");
    return state;
}

simple_json::Value GameState::to_dict() const {
    simple_json::Value::Object object;
    object["player"] = player_state_to_dict(player);
    object["inventory"] = inventory_state_to_dict(inventory);
    object["story_state"] = story_state.to_dict();
    object["quest_state"] = quest_state.to_dict();
    object["graph"] = graph.to_dict();
    object["current_location_id"] = current_location_id;
    object["session"] = session_state_to_dict(session);

    simple_json::Value::Array events;
    for (const GeneratedEvent& event : event_history) {
        events.emplace_back(generated_event_to_dict(event));
    }
    object["event_history"] = events;

    if (pending_encounter.has_value()) {
        object["pending_encounter"] = runtime_combat_setup_to_dict(*pending_encounter);
    } else {
        object["pending_encounter"] = simple_json::Value();
    }
    return object;
}

GameState GameState::from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("GameState::from_dict expected an object");
    }

    const auto& object = value.as_object();
    GameState state;
    state.player = player_state_from_dict(object.at("player"));
    state.inventory = inventory_state_from_dict(object.at("inventory"));
    state.story_state = StoryState::from_dict(object.at("story_state"));
    if (object.contains("quest_state")) {
        state.quest_state = QuestState::from_dict(object.at("quest_state"));
    } else {
        state.quest_state = QuestState::create_default(state.story_state);
    }
    state.graph = KnowledgeGraph::from_dict(object.at("graph"));
    state.current_location_id = object.at("current_location_id").as_string();
    state.session = session_state_from_dict(object.at("session"));
    for (const simple_json::Value& event_value : object.at("event_history").as_array()) {
        state.event_history.push_back(generated_event_from_dict(event_value));
    }
    if (object.contains("pending_encounter") && !object.at("pending_encounter").is_null()) {
        state.pending_encounter = runtime_combat_setup_from_dict(object.at("pending_encounter"));
    }

    sync_player_node(state);
    return state;
}
