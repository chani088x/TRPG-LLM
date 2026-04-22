#pragma once

#include "models.hpp"
#include "simple_json.hpp"

#include <cstddef>
#include <string>
#include <vector>

struct StoryBeat {
    int turn = 0;
    bool checkpoint = false;
    std::string location_name;
    std::string title;
    std::string summary;
    std::string category;
    std::string subtype;
};

struct StoryThread {
    std::string id;
    std::string description;
    std::string status = "open";
    int introduced_turn = 0;
    int resolved_turn = 0;
};

struct EnemyMemory {
    int turn = 0;
    std::string monster_name;
    std::string monster_type;
    std::string role;
    std::string threat_level;
};

class StoryState {
public:
    static StoryState create_default();

    void register_event(const GeneratedEvent& generated_event, const std::string& location_name);

    std::string build_prompt_context(std::size_t char_budget = 1200) const;
    std::string build_dialogue_guide(std::size_t char_budget = 320) const;
    std::string build_enemy_variety_guide(std::size_t char_budget = 420) const;

    simple_json::Value to_dict() const;
    static StoryState from_dict(const simple_json::Value& value);

    int current_act() const;
    int total_acts() const;
    int completed_checkpoints() const;
    const std::string& act_title() const;
    const std::string& act_goal() const;
    int open_thread_count() const;
    int resolved_thread_count() const;

private:
    void refresh_act_frame();
    void refresh_story_question();
    void open_thread(const std::string& description, int introduced_turn);
    void resolve_thread_by_id(const std::string& thread_id, int resolved_turn);
    void resolve_oldest_open_thread(int resolved_turn);
    void record_act_recap();
    void trim_recent_history();
    void trim_thread_history();
    void trim_enemy_history();

    std::string world_premise_;
    std::string player_role_;
    std::string main_goal_;
    std::string looming_threat_;
    std::string recent_checkpoint_title_;
    std::string story_tone_;
    std::string enemy_faction_;
    std::string enemy_leader_;
    std::string cursed_relic_;
    std::string final_destination_;
    std::string story_motif_;
    std::string current_story_question_;

    int total_acts_ = 4;
    int current_act_ = 1;
    int completed_checkpoints_ = 0;

    std::string act_title_;
    std::string act_goal_;
    std::string act_pressure_;

    std::vector<StoryThread> threads_;
    std::vector<StoryBeat> recent_beats_;
    std::vector<EnemyMemory> recent_enemies_;
    std::vector<std::string> completed_act_recaps_;
    int next_thread_id_ = 1;
};
