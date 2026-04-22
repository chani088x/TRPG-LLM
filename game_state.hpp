#pragma once

#include "knowledge_graph.hpp"
#include "models.hpp"
#include "quest_state.hpp"
#include "simple_json.hpp"
#include "story_state.hpp"

#include <optional>
#include <string>
#include <vector>

struct PlayerState {
    std::string id;
    std::string name;
    int level = 1;
    int max_hp = 100;
    int current_hp = 100;
    int attack = 12;
    int defense = 8;
    int accuracy = 80;
    int mana = 20;
    int speed = 10;
};

struct InventoryEntry {
    std::string instance_id;
    ItemData item;
    bool equipped = false;
    int quantity = 1;
};

struct InventoryState {
    std::vector<InventoryEntry> items;
};

struct SessionState {
    int current_turn = 0;
    int max_turns = 12;
    unsigned int rng_seed = 0;
    bool boss_ready = false;
    bool game_completed = false;
};

struct GameState {
    PlayerState player;
    InventoryState inventory;
    StoryState story_state;
    QuestState quest_state;
    KnowledgeGraph graph;
    std::string current_location_id;
    std::vector<GeneratedEvent> event_history;
    std::optional<RuntimeCombatSetup> pending_encounter;
    SessionState session;

    static GameState create_default(unsigned int rng_seed = 0);

    simple_json::Value to_dict() const;
    static GameState from_dict(const simple_json::Value& value);
};
