#include "ollama_backend.hpp"
#include "logging.hpp"

#include <stdexcept>

namespace {

simple_json::Value::Array messages_to_json(const std::vector<ChatMessage>& messages) {
    simple_json::Value::Array array;
    for (const ChatMessage& message : messages) {
        simple_json::Value::Object item;
        item["role"] = message.role;
        item["content"] = message.content;
        array.emplace_back(item);
    }
    return array;
}

}  // namespace

OllamaBackend::OllamaBackend(AppConfig config) : config_(std::move(config)) {}

std::string OllamaBackend::generate(const std::string& prompt,
                                    const simple_json::Value& format_schema,
                                    std::optional<double> temperature_override) {
    app_logging::debug("Ollama generate request prepared for model '" + config_.llm.model +
                       "' with prompt length " + std::to_string(prompt.size()));
    simple_json::Value::Object options;
    options["temperature"] = temperature_override.value_or(config_.llm.temperature);
    options["num_ctx"] = config_.llm.num_ctx;
    options["num_predict"] = config_.llm.max_tokens;

    simple_json::Value::Object payload;
    payload["model"] = config_.llm.model;
    payload["prompt"] = prompt;
    payload["stream"] = false;
    payload["think"] = false;
    if (!format_schema.is_null()) {
        payload["format"] = format_schema;
    }
    payload["keep_alive"] = config_.llm.keep_alive;
    payload["options"] = options;

    const std::string response_body =
        http_client_.post_json(make_url(config_.llm.generate_endpoint), simple_json::Value(payload).dump());
    app_logging::debug("Ollama generate response body length: " + std::to_string(response_body.size()));
    app_logging::debug_block("ollama.generate.response_body", response_body);
    const simple_json::Value response_json = simple_json::parse(response_body);
    if (!response_json.is_object() || !response_json.contains("response")) {
        throw std::runtime_error("Ollama /api/generate response missing 'response' field");
    }
    return response_json.at("response").as_string();
}

std::string OllamaBackend::chat(const std::vector<ChatMessage>& messages,
                                const simple_json::Value& format_schema,
                                std::optional<double> temperature_override) {
    app_logging::debug("Ollama chat request prepared for model '" + config_.llm.model +
                       "' with " + std::to_string(messages.size()) + " messages");
    simple_json::Value::Object options;
    options["temperature"] = temperature_override.value_or(config_.llm.temperature);
    options["num_ctx"] = config_.llm.num_ctx;
    options["num_predict"] = config_.llm.max_tokens;

    simple_json::Value::Object payload;
    payload["model"] = config_.llm.model;
    payload["messages"] = messages_to_json(messages);
    payload["stream"] = false;
    payload["think"] = false;
    if (!format_schema.is_null()) {
        payload["format"] = format_schema;
    }
    payload["keep_alive"] = config_.llm.keep_alive;
    payload["options"] = options;

    const std::string response_body =
        http_client_.post_json(make_url(config_.llm.chat_endpoint), simple_json::Value(payload).dump());
    app_logging::debug("Ollama chat response body length: " + std::to_string(response_body.size()));
    app_logging::debug_block("ollama.chat.response_body", response_body);
    const simple_json::Value response_json = simple_json::parse(response_body);
    if (!response_json.is_object() || !response_json.contains("message")) {
        throw std::runtime_error("Ollama /api/chat response missing 'message' field");
    }
    const simple_json::Value& message = response_json.at("message");
    if (!message.is_object() || !message.contains("content")) {
        throw std::runtime_error("Ollama /api/chat message missing 'content' field");
    }
    return message.at("content").as_string();
}

std::string OllamaBackend::make_url(const std::string& endpoint) const {
    if (config_.llm.base_url.empty()) {
        throw std::runtime_error("LLM base URL cannot be empty");
    }
    if (endpoint.empty()) {
        throw std::runtime_error("LLM endpoint cannot be empty");
    }

    const bool base_has_slash = config_.llm.base_url.back() == '/';
    const bool endpoint_has_slash = endpoint.front() == '/';
    if (base_has_slash && endpoint_has_slash) {
        return config_.llm.base_url.substr(0, config_.llm.base_url.size() - 1) + endpoint;
    }
    if (!base_has_slash && !endpoint_has_slash) {
        return config_.llm.base_url + "/" + endpoint;
    }
    return config_.llm.base_url + endpoint;
}
