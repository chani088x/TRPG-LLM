#include "llamacpp_backend.hpp"

#include <stdexcept>

std::string LlamaCppBackend::generate(const std::string& prompt,
                                      const simple_json::Value& format_schema,
                                      std::optional<double> temperature_override) {
    (void)prompt;
    (void)format_schema;
    (void)temperature_override;
    throw std::logic_error("NotImplementedError: LlamaCppBackend is intentionally stubbed.");
}

std::string LlamaCppBackend::chat(const std::vector<ChatMessage>& messages,
                                  const simple_json::Value& format_schema,
                                  std::optional<double> temperature_override) {
    (void)messages;
    (void)format_schema;
    (void)temperature_override;
    throw std::logic_error("NotImplementedError: LlamaCppBackend is intentionally stubbed.");
}
