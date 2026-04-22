#pragma once

#include "models.hpp"
#include "simple_json.hpp"
#include "story_state.hpp"

#include <string>
#include <vector>

struct QuestObjective {
    std::string id;
    std::string title;
    std::string description;
    std::string type;
    std::string status = "active";
    int introduced_turn = 0;
    int resolved_turn = 0;
};

struct QuestUpdate {
    std::vector<std::string> opened_objective_ids;
    std::vector<std::string> completed_objective_ids;
    std::string primary_objective_id;
    std::string summary;

    simple_json::Value to_dict() const;
};

class QuestState {
public:
    static QuestState create_default(const StoryState& story_state);

    QuestUpdate register_event(const GeneratedEvent& generated_event,
                               const std::string& location_name,
                               const StoryState& story_state);

    int active_objective_count() const;
    int completed_objective_count() const;
    std::string primary_objective_id() const;
    std::string primary_objective_title() const;
    std::string primary_objective_description() const;
    bool finale_ready() const;

    simple_json::Value to_dict() const;
    static QuestState from_dict(const simple_json::Value& value);

private:
    std::string open_objective(const std::string& title,
                               const std::string& description,
                               const std::string& type,
                               int introduced_turn,
                               QuestUpdate* update);
    bool complete_objective_by_id(const std::string& id, int resolved_turn, QuestUpdate* update);
    bool complete_oldest_active_of_type(const std::string& type, int resolved_turn, QuestUpdate* update);
    void set_primary_objective(const std::string& id, QuestUpdate* update);
    void sync_act_objective(const StoryState& story_state, int turn, QuestUpdate* update);
    void refresh_main_objective(const StoryState& story_state);
    void trim_completed_history();

    std::vector<QuestObjective> objectives_;
    int next_objective_id_ = 1;
    int tracked_act_ = 1;
    bool finale_ready_ = false;
    std::string main_objective_id_;
    std::string current_act_objective_id_;
    std::string primary_objective_id_;
};
