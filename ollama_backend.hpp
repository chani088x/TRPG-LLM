#pragma once

#include "config.hpp"
#include "http_client.hpp"
#include "llm_backend.hpp"

#include <optional>
#include <string>
#include <vector>

class OllamaBackend : public LLMBackend {
public:
    explicit OllamaBackend(AppConfig config);

    std::string generate(const std::string& prompt,
                         const simple_json::Value& format_schema,
                         std::optional<double> temperature_override = std::nullopt) override;

    std::string chat(const std::vector<ChatMessage>& messages,
                     const simple_json::Value& format_schema,
                     std::optional<double> temperature_override = std::nullopt) override;

private:
    std::string make_url(const std::string& endpoint) const;

    AppConfig config_;
    HttpClient http_client_;
};
