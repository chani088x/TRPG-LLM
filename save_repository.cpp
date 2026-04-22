#include "save_repository.hpp"

#include "logging.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

SaveRepository::SaveRepository(std::string base_directory)
    : base_directory_(std::move(base_directory)) {}

void SaveRepository::save(const GameState& state, const std::string& slot_name) const {
    const std::filesystem::path path(resolve_path(slot_name));
    std::filesystem::create_directories(path.parent_path());

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        throw std::runtime_error("Failed to open save file for writing: " + path.string());
    }

    output << state.to_dict().dump(2);
    if (!output.good()) {
        throw std::runtime_error("Failed to write save file: " + path.string());
    }

    app_logging::info("Saved session snapshot to " + path.string());
}

GameState SaveRepository::load(const std::string& slot_name) const {
    const std::filesystem::path path(resolve_path(slot_name));
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error("Failed to open save file for reading: " + path.string());
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (!input.good() && !input.eof()) {
        throw std::runtime_error("Failed to read save file: " + path.string());
    }

    app_logging::info("Loaded session snapshot from " + path.string());
    return GameState::from_dict(simple_json::parse(buffer.str()));
}

std::string SaveRepository::resolve_path(const std::string& slot_name) const {
    return (std::filesystem::path(base_directory_) / (slot_name + ".json")).string();
}
