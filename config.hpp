#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct LlmConfig {
    std::string backend = "ollama";
    std::string base_url = "http://localhost:11434";
    std::string model = "gemma4:26b";
    std::string chat_endpoint = "/api/chat";
    std::string generate_endpoint = "/api/generate";
    double temperature = 0.7;
    double structured_temperature = 0.15;
    double narrative_temperature = 0.75;
    int max_tokens = 2048;
    int num_ctx = 8192;
    int keep_alive = -1;
};

struct GenerationConfig {
    int max_retries = 3;
    int item_min = 1;
    int item_max = 2;
};

struct GameConfig {
    int dice_sides = 20;
    std::vector<int> checkpoint_turns {3, 6, 9, 12};
};

struct KgConfig {
    int bfs_depth = 1;
    int max_context_tokens = 1000;
    int prompt_input_budget = 2000;
};

struct PathsConfig {
    std::string schema_name = "embedded_event_item_schema";
    std::string prompt_template_name = "embedded_prompt_template";
};

struct AppConfig {
    LlmConfig llm;
    GenerationConfig generation;
    GameConfig game;
    KgConfig kg;
    PathsConfig paths;
};

AppConfig load_config();
bool is_checkpoint_turn(const AppConfig& config, int turn);
std::size_t context_char_budget(const AppConfig& config);
