#pragma once

#include "event_applier.hpp"
#include "game_state.hpp"

#include <string>

class TurnLogWriter {
public:
    explicit TurnLogWriter(std::string log_path = "logs/turn_log.jsonl");

    void start_new_session(const GameState& state) const;
    void append_turn(const GameState& state, const AppliedEventResult& result) const;
    std::string path() const;

private:
    std::string log_path_;
};
