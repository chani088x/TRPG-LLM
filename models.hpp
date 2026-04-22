#pragma once

#include <optional>
#include <string>
#include <vector>

struct ChatMessage {
    std::string role;
    std::string content;
};

struct EffectData {
    std::string application;
    std::string stat;
    int delta = 0;
    int duration_turns = 0;
    std::string summary;
};

struct ItemData {
    std::string name;
    std::string type;
    EffectData effect;
    std::string rarity;
};

struct EventData {
    std::string title;
    std::string description;
    std::string category;
    std::string subtype;
    bool is_checkpoint = false;
    int turn = 0;
    int roll = 0;
};

struct SceneLine {
    std::string speaker;
    std::string line_type;
    std::string text;
};

struct ResponseOption {
    std::string id;
    std::string label;
    std::string spoken_text;
};

struct SkillDefinition {
    std::string id;
    std::string name;
    std::string category;
    std::string targeting;
    std::string power_tier;
    std::string effect_type;
    std::string cooldown_tier;
    std::string trigger_condition;
    std::string flavor_summary;
};

struct MonsterDefinition {
    std::string id;
    std::string monster_name;
    std::string monster_type;
    std::string role;
    std::string content_rarity;
    std::string threat_level;
    std::string flavor_description;
    std::string intro_line;
    std::string hp_tier;
    std::string attack_tier;
    std::string defense_tier;
    std::string speed_tier;
    std::vector<std::string> weakness_tags;
    std::vector<std::string> resistance_tags;
    std::vector<SkillDefinition> skills;
};

struct EncounterDefinition {
    std::string encounter_id;
    int turn = 0;
    bool is_checkpoint = false;
    std::string battle_hook;
    std::string encounter_summary;
    std::vector<std::string> encounter_tags;
    std::vector<std::string> terrain_tags;
    MonsterDefinition primary_monster;
};

struct CombatBalanceProfile {
    int act_index = 1;
    int player_level = 1;
    double hp_scalar = 1.0;
    double damage_scalar = 1.0;
    double defense_scalar = 1.0;
    double speed_scalar = 1.0;
};

struct ResolvedStatBlock {
    int max_hp = 0;
    int attack = 0;
    int defense = 0;
    int speed = 0;
    int accuracy = 0;
};

struct ResolvedSkillSpec {
    SkillDefinition definition;
    int power_value = 0;
    int cooldown_rounds = 0;
};

struct RuntimeCombatSetup {
    EncounterDefinition encounter;
    CombatBalanceProfile balance_profile;
    ResolvedStatBlock enemy_stats;
    std::vector<ResolvedSkillSpec> enemy_skills;
};

struct PlayerCombatState {
    std::string player_id;
    std::string name;
    int level = 1;
    int max_hp = 0;
    int current_hp = 0;
    int attack = 0;
    int defense = 0;
    int accuracy = 0;
    int mana = 0;
    int speed = 0;
};

struct GeneratedEvent {
    EventData event;
    std::vector<ItemData> items;
    std::optional<EncounterDefinition> encounter;
    std::vector<SceneLine> scene_lines;
    std::vector<SceneLine> conversation_lines;
    std::vector<ResponseOption> response_options;
    std::string selected_response_id;
    std::string selected_response_text;
};

struct NarrativeSegment {
    std::string heading;
    std::string body;
    std::vector<SceneLine> lines;
};

enum class NodeType {
    Item,
    Monster,
    Player,
    Location,
    Effect
};
