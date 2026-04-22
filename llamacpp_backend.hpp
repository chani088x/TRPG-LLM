#pragma once

#include "llm_backend.hpp"

#include <optional>
#include <string>
#include <vector>

class LlamaCppBackend : public LLMBackend {
public:
    std::string generate(const std::string& prompt,
                         const simple_json::Value& format_schema,
                         std::optional<double> temperature_override = std::nullopt) override;

    std::string chat(const std::vector<ChatMessage>& messages,
                     const simple_json::Value& format_schema,
                     std::optional<double> temperature_override = std::nullopt) override;
};
