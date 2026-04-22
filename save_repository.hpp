#pragma once

#include "game_state.hpp"

#include <string>

class SaveRepository {
public:
    explicit SaveRepository(std::string base_directory = "saves");

    void save(const GameState& state, const std::string& slot_name) const;
    GameState load(const std::string& slot_name) const;
    std::string resolve_path(const std::string& slot_name) const;

private:
    std::string base_directory_;
};
