#include "turn_log_writer.hpp"

#include "logging.hpp"
#include "model_serialization.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace {

simple_json::Value player_snapshot_to_dict(const PlayerState& player) {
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

simple_json::Value session_log_entry(const GameState& state) {
    simple_json::Value::Object object;
    object["kind"] = "session_start";
    object["seed"] = static_cast<int>(state.session.rng_seed);
    object["max_turns"] = state.session.max_turns;
    object["current_location_id"] = state.current_location_id;
    object["player"] = player_snapshot_to_dict(state.player);
    object["quest_state"] = state.quest_state.to_dict();
    return object;
}

simple_json::Value turn_log_entry(const GameState& state, const AppliedEventResult& result) {
    simple_json::Value::Object object;
    object["kind"] = "turn";
    object["seed"] = static_cast<int>(state.session.rng_seed);
    object["turn"] = result.turn;
    object["player"] = player_snapshot_to_dict(state.player);
    object["current_location_id"] = state.current_location_id;
    object["inventory_size"] = static_cast<int>(state.inventory.items.size());
    object["open_threads"] = state.story_state.open_thread_count();
    object["resolved_threads"] = state.story_state.resolved_thread_count();
    object["active_objectives"] = state.quest_state.active_objective_count();
    object["completed_objectives"] = state.quest_state.completed_objective_count();
    object["primary_objective_title"] = state.quest_state.primary_objective_title();
    object["primary_objective_description"] = state.quest_state.primary_objective_description();
    object["result"] = result.to_dict();
    if (!state.event_history.empty()) {
        object["event"] = generated_event_to_dict(state.event_history.back());
    }
    return object;
}

void append_jsonl(const std::string& path, const simple_json::Value& value, bool truncate) {
    const std::filesystem::path file_path(path);
    std::filesystem::create_directories(file_path.parent_path());

    const std::ios::openmode mode = std::ios::binary | std::ios::out | (truncate ? std::ios::trunc : std::ios::app);
    std::ofstream output(file_path, mode);
    if (!output.is_open()) {
        throw std::runtime_error("Failed to open turn log file: " + file_path.string());
    }

    output << value.dump() << '\n';
    if (!output.good()) {
        throw std::runtime_error("Failed to write turn log file: " + file_path.string());
    }
}

}  // namespace

TurnLogWriter::TurnLogWriter(std::string log_path)
    : log_path_(std::move(log_path)) {}

void TurnLogWriter::start_new_session(const GameState& state) const {
    append_jsonl(log_path_, session_log_entry(state), true);
    app_logging::info("Started turn log at " + log_path_);
}

void TurnLogWriter::append_turn(const GameState& state, const AppliedEventResult& result) const {
    append_jsonl(log_path_, turn_log_entry(state, result), false);
}

std::string TurnLogWriter::path() const {
    return log_path_;
}
