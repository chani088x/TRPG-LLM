#include "config.hpp"

#include <cstdlib>
#include <stdexcept>

namespace {

std::string get_env_or_default(const char* key, const std::string& fallback) {
    const char* value = std::getenv(key);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    return std::string(value);
}

double get_env_double_or_default(const char* key, double fallback) {
    const char* value = std::getenv(key);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    try {
        return std::stod(value);
    } catch (const std::exception&) {
        return fallback;
    }
}

int get_env_int_or_default(const char* key, int fallback) {
    const char* value = std::getenv(key);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    try {
        return std::stoi(value);
    } catch (const std::exception&) {
        return fallback;
    }
}

}  // namespace

AppConfig load_config() {
    AppConfig config;
    config.llm.backend = get_env_or_default("LLM_BACKEND", config.llm.backend);
    config.llm.base_url = get_env_or_default("LLM_BASE_URL", config.llm.base_url);
    config.llm.model = get_env_or_default("LLM_MODEL", config.llm.model);
    config.llm.chat_endpoint = get_env_or_default("LLM_CHAT_ENDPOINT", config.llm.chat_endpoint);
    config.llm.generate_endpoint = get_env_or_default("LLM_GENERATE_ENDPOINT", config.llm.generate_endpoint);
    config.llm.temperature = get_env_double_or_default("LLM_TEMPERATURE", config.llm.temperature);
    config.llm.structured_temperature =
        get_env_double_or_default("LLM_STRUCTURED_TEMPERATURE", config.llm.structured_temperature);
    config.llm.narrative_temperature =
        get_env_double_or_default("LLM_NARRATIVE_TEMPERATURE", config.llm.narrative_temperature);
    config.llm.max_tokens = get_env_int_or_default("LLM_MAX_TOKENS", config.llm.max_tokens);
    config.llm.num_ctx = get_env_int_or_default("LLM_NUM_CTX", config.llm.num_ctx);
    config.llm.keep_alive = get_env_int_or_default("LLM_KEEP_ALIVE", config.llm.keep_alive);
    return config;
}

bool is_checkpoint_turn(const AppConfig& config, int turn) {
    for (const int checkpoint_turn : config.game.checkpoint_turns) {
        if (checkpoint_turn == turn) {
            return true;
        }
    }
    return false;
}

std::size_t context_char_budget(const AppConfig& config) {
    if (config.kg.max_context_tokens <= 0) {
        throw std::runtime_error("kg.max_context_tokens must be positive");
    }
    return static_cast<std::size_t>(config.kg.max_context_tokens) * 4U;
}
