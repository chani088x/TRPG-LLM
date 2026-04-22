#pragma once

#include "game_state.hpp"
#include "simple_json.hpp"

#include <optional>
#include <string>
#include <vector>

struct AppliedEventResult {
    int turn = 0;
    int roll = 0;
    bool checkpoint = false;
    bool location_changed = false;
    std::string previous_location_id;
    std::string current_location_id;
    std::string current_location_name;
    std::vector<std::string> granted_item_ids;
    std::vector<std::string> opened_objective_ids;
    std::vector<std::string> completed_objective_ids;
    std::string primary_objective_id;
    std::string primary_objective_title;
    std::string primary_objective_description;
    std::string quest_update_summary;
    std::optional<RuntimeCombatSetup> encounter;

    simple_json::Value to_dict() const;
};

class EventApplier {
public:
    AppliedEventResult apply(GameState& state, const GeneratedEvent& generated_event) const;

private:
    std::string resolve_location_name(const KnowledgeGraph& graph, const std::string& location_id) const;
    std::string maybe_transition_location(GameState& state, const GeneratedEvent& generated_event) const;
    void sync_player_node(GameState& state) const;
    void add_effect_node(KnowledgeGraph& graph,
                         const std::string& item_id,
                         const ItemData& item,
                         int turn,
                         int index) const;
    void project_event_to_graph(GameState& state,
                                const GeneratedEvent& generated_event,
                                const std::string& location_id,
                                std::vector<std::string>& granted_item_ids) const;
};
