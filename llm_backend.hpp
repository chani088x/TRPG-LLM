#pragma once

#include "models.hpp"
#include "simple_json.hpp"

#include <optional>
#include <string>
#include <vector>

class LLMBackend {
public:
    virtual ~LLMBackend() = default;

    virtual std::string generate(const std::string& prompt,
                                 const simple_json::Value& format_schema,
                                 std::optional<double> temperature_override = std::nullopt) = 0;

    virtual std::string chat(const std::vector<ChatMessage>& messages,
                             const simple_json::Value& format_schema,
                             std::optional<double> temperature_override = std::nullopt) = 0;
};
