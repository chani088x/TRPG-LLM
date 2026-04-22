#include "narrative_generator.hpp"

#include "language_policy.hpp"
#include "logging.hpp"

#include <sstream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::set<std::string>& valid_scene_line_types() {
    static const std::set<std::string> values {"narration", "action", "dialogue", "thought"};
    return values;
}

bool contains_dialogue_marker(const std::string& text) {
    return text.find('"') != std::string::npos ||
           text.find("“") != std::string::npos ||
           text.find("”") != std::string::npos ||
           text.find("「") != std::string::npos ||
           text.find("」") != std::string::npos;
}

bool is_missing_dialogue_error(const std::exception& error) {
    return std::string(error.what()) == "Narrative body must contain at least one direct dialogue line";
}

simple_json::Value build_narrative_format_schema() {
    using Object = simple_json::Value::Object;
    using Array = simple_json::Value::Array;

    Object line_properties;
    line_properties["speaker"] = simple_json::Value(Object {{"type", "string"}});
    line_properties["line_type"] = simple_json::Value(Object {{"type", "string"},
                                                               {"enum", Array {"narration", "action", "dialogue", "thought"}}});
    line_properties["text"] = simple_json::Value(Object {{"type", "string"}});

    Array line_required;
    line_required.emplace_back("speaker");
    line_required.emplace_back("line_type");
    line_required.emplace_back("text");

    Object line_schema;
    line_schema["type"] = "object";
    line_schema["properties"] = line_properties;
    line_schema["required"] = line_required;

    Object properties;
    properties["heading"] = simple_json::Value(Object {{"type", "string"}});
    properties["body"] = simple_json::Value(Object {{"type", "string"}});
    properties["lines"] = simple_json::Value(Object {{"type", "array"},
                                                     {"minItems", 3},
                                                     {"maxItems", 6},
                                                     {"items", line_schema}});

    Array required;
    required.emplace_back("heading");
    required.emplace_back("body");
    required.emplace_back("lines");

    Object schema;
    schema["type"] = "object";
    schema["properties"] = properties;
    schema["required"] = required;
    return schema;
}

const simple_json::Value::Object& require_object(const simple_json::Value& value, const char* context) {
    if (!value.is_object()) {
        throw std::runtime_error(std::string(context) + " must be an object");
    }
    return value.as_object();
}

std::string require_string_field(const simple_json::Value::Object& object,
                                 const std::string& key,
                                 const char* context) {
    const auto it = object.find(key);
    if (it == object.end() || !it->second.is_string()) {
        throw std::runtime_error(std::string(context) + "." + key + " must be a string");
    }
    return it->second.as_string();
}

}  // namespace

NarrativeGenerator::NarrativeGenerator(LLMBackend& llm,
                                       const StoryState& story_state,
                                       AppConfig config)
    : llm_(llm), story_state_(story_state), config_(std::move(config)) {}

NarrativeSegment NarrativeGenerator::generate_prologue(const std::string& player_name,
                                                       const std::string& starting_location) const {
    std::ostringstream extra;
    extra << "목적: 이야기의 도입부인 프롤로그를 쓴다.\n"
          << "주인공 이름: " << player_name << '\n'
          << "시작 위치: " << starting_location << '\n'
          << "분량: heading 1줄 + body 4~6문장.\n"
          << "첫 장면이 시작되기 직전의 공기와 위협, 목표를 강하게 깔아라.\n"
          << "반드시 짧은 직접 대사 1개 이상을 포함하라.\n";
    return generate_segment("프롤로그", extra.str(), true);
}

NarrativeSegment NarrativeGenerator::generate_checkpoint_story(
    const GeneratedEvent& checkpoint_event,
    const std::vector<GeneratedEvent>& event_history) const {
    std::ostringstream extra;
    extra << "목적: 체크포인트 사건을 중심으로 길고 인상적인 장면 서사를 쓴다.\n"
          << "방금 체크포인트 사건 제목: " << checkpoint_event.event.title << '\n'
          << "방금 체크포인트 사건 설명: " << checkpoint_event.event.description << '\n'
          << "분량: heading 1줄 + body 6~9문장.\n"
          << "직전까지 이어진 사건들의 압박이 한순간에 응축되어야 하며, 주인공의 감정과 감각 묘사를 반드시 포함하라.\n"
          << "이번 장면에서 드러난 진실, 위협, 상처, 결심을 함께 담아라.\n"
          << "반드시 직접 대사 1~2개를 포함하라.\n"
          << "마지막 문장은 다음 여정을 피할 수 없게 만드는 여운으로 끝내라.\n"
          << summarize_event_history(event_history);
    return generate_segment("체크포인트 서사", extra.str(), true);
}

NarrativeSegment NarrativeGenerator::generate_act_transition(const GeneratedEvent& checkpoint_event) const {
    std::ostringstream extra;
    extra << "목적: 체크포인트 직후 다음 장으로 넘어가는 장 전환 서사를 쓴다.\n"
          << "방금 체크포인트 사건 제목: " << checkpoint_event.event.title << '\n'
          << "방금 체크포인트 사건 설명: " << checkpoint_event.event.description << '\n'
          << "현재 StoryState 기준 Act: " << story_state_.current_act() << "/" << story_state_.total_acts()
          << " - " << story_state_.act_title() << '\n'
          << "분량: heading 1줄 + body 4~6문장.\n"
          << "직전 사건의 여파가 다음 장 목표로 자연스럽게 이어져야 한다.\n"
          << "반드시 짧은 직접 대사 1개 이상을 포함하라.\n";
    return generate_segment("장 전환", extra.str(), true);
}

NarrativeSegment NarrativeGenerator::generate_epilogue(const std::vector<GeneratedEvent>& event_history) const {
    std::ostringstream extra;
    extra << "목적: 12턴 종료 후 보스전 직전의 에필로그를 쓴다.\n"
          << "분량: heading 1줄 + body 5~7문장.\n"
          << "이야기는 끝내지 말고, 최종 결전을 앞둔 클라이맥스 직전의 긴장으로 마무리하라.\n"
          << "반드시 짧은 직접 대사 1개 이상을 포함하라.\n"
          << summarize_event_history(event_history);
    return generate_segment("에필로그", extra.str(), true);
}

std::string NarrativeGenerator::build_prompt(const std::string& prompt_purpose,
                                             const std::string& extra_context,
                                             const std::string& previous_response,
                                             const std::string& previous_error) const {
    std::ostringstream prompt;
    prompt << "당신은 중세 다크 판타지 장편 서사를 쓰는 소설가입니다.\n"
           << "반드시 유효한 JSON 객체 하나만 출력하세요. 마크다운, 코드블록, 설명문은 금지입니다.\n"
           << "JSON 형식은 {\"heading\":\"...\",\"body\":\"...\"} 입니다.\n"
           << "heading과 body는 모두 자연스러운 한국어 문자열이어야 합니다.\n"
           << "body는 감각적이고 연결감 있는 한국어 문단이어야 하며, 이미 열린 떡밥과 적대 세력의 흐름을 이어가야 합니다.\n"
           << "추가로 lines 배열을 포함하세요. 각 line은 speaker, line_type, text를 가져야 합니다.\n"
           << "line_type은 narration, action, dialogue, thought 중 하나여야 합니다.\n"
           << "직접 대사가 필요하면 반드시 「 와 」를 사용하고 짧고 선명하게 작성하세요.\n"
           << "다음 단어들은 시스템 전용 언어이므로 출력 텍스트에서 절대 사용 금지입니다: "
           << joined_reserved_terms() << "\n"
           << "같은 의미라도 서사적인 표현으로 우회하세요.\n"
           << "새 고유명사를 불필요하게 늘리지 말고 StoryState의 기존 요소를 재사용하세요.\n"
           << "생성 목적: " << prompt_purpose << '\n'
           << story_state_.build_prompt_context(1600) << '\n'
           << story_state_.build_dialogue_guide(320) << '\n'
           << extra_context;

    if (!previous_response.empty() && !previous_error.empty()) {
        prompt << "\n직전의 잘못된 JSON 응답:\n"
               << previous_response
               << "\n검증 오류:\n"
               << previous_error
               << "\n오류를 고쳐서 JSON 객체 하나만 다시 반환하세요.";
    }

    return prompt.str();
}

std::string NarrativeGenerator::fallback_dialogue_for(const std::string& prompt_purpose) const {
    if (prompt_purpose == "프롤로그") {
        return "「살아남으려면 안개보다 먼저 움직여야 한다.」";
    }
    if (prompt_purpose == "체크포인트 서사") {
        return "「이제야 보이는군. 놈들이 숨기던 피의 길이.」";
    }
    if (prompt_purpose == "장 전환") {
        return "「멈출 수는 없다. 다음 흔적이 아직 식지 않았어.」";
    }
    if (prompt_purpose == "에필로그") {
        return "「끝을 보려면 저 문 너머로 가야 한다.」";
    }
    return "「아직 끝난 게 아니다.」";
}

NarrativeSegment NarrativeGenerator::generate_segment(const std::string& prompt_purpose,
                                                      const std::string& extra_context,
                                                      bool require_dialogue) const {
    std::string previous_response;
    std::string previous_error;

    for (int attempt = 1; attempt <= config_.generation.max_retries; ++attempt) {
        const std::string prompt =
            build_prompt(prompt_purpose, extra_context, previous_response, previous_error);
        app_logging::debug("Narrative generation attempt " + std::to_string(attempt) +
                           " for segment '" + prompt_purpose + "'");
        app_logging::debug_block("narrative.prompt", prompt);
        const std::string raw_response =
            llm_.generate(prompt, build_narrative_format_schema(), config_.llm.narrative_temperature);
        try {
            NarrativeSegment parsed = parse_and_validate(raw_response, require_dialogue);
            app_logging::debug_block("narrative.raw_response", raw_response);
            app_logging::info("Narrative generation succeeded for segment '" + prompt_purpose +
                              "' on attempt " + std::to_string(attempt));
            return parsed;
        } catch (const std::exception& error) {
            if (require_dialogue && is_missing_dialogue_error(error)) {
                try {
                    NarrativeSegment segment = parse_and_validate(raw_response, false);
                    app_logging::warn("Narrative dialogue fallback injected for segment '" +
                                      prompt_purpose + "'");
                    return inject_fallback_dialogue(std::move(segment), prompt_purpose);
                } catch (const std::exception&) {
                }
            }
            previous_response = raw_response;
            previous_error = error.what();
            app_logging::warn("Narrative generation parse failed on attempt " +
                              std::to_string(attempt) + " for segment '" + prompt_purpose +
                              "': " + previous_error);
            app_logging::debug_block("narrative.failed_raw_response", previous_response);
            if (attempt == config_.generation.max_retries) {
                throw std::runtime_error("Narrative generation failed after " +
                                         std::to_string(config_.generation.max_retries) +
                                         " attempts: " + previous_error +
                                         "\nRaw response:\n" + previous_response);
            }
        }
    }

    throw std::runtime_error("Narrative generation loop exited unexpectedly");
}

NarrativeSegment NarrativeGenerator::parse_and_validate(const std::string& raw_response,
                                                        bool require_dialogue) const {
    const simple_json::Value root_value = simple_json::parse(raw_response);
    const simple_json::Value::Object& root = require_object(root_value, "narrative");

    NarrativeSegment segment;
    segment.heading = require_string_field(root, "heading", "narrative");
    segment.body = require_string_field(root, "body", "narrative");

    const auto lines_it = root.find("lines");
    if (lines_it == root.end() || !lines_it->second.is_array()) {
        throw std::runtime_error("narrative.lines must be an array");
    }
    for (const simple_json::Value& line_value : lines_it->second.as_array()) {
        const simple_json::Value::Object& line = require_object(line_value, "narrative.line");
        SceneLine scene_line;
        scene_line.speaker = require_string_field(line, "speaker", "narrative.line");
        scene_line.line_type = require_string_field(line, "line_type", "narrative.line");
        scene_line.text = require_string_field(line, "text", "narrative.line");
        if (valid_scene_line_types().find(scene_line.line_type) == valid_scene_line_types().end()) {
            throw std::runtime_error("narrative.line.line_type must be a supported enum value");
        }
        validate_no_reserved_terms("narrative.line.speaker", scene_line.speaker);
        validate_no_reserved_terms("narrative.line.text", scene_line.text);
        segment.lines.push_back(std::move(scene_line));
    }

    validate_no_reserved_terms("narrative.heading", segment.heading);
    validate_no_reserved_terms("narrative.body", segment.body);
    bool has_dialogue = contains_dialogue_marker(segment.body);
    if (!has_dialogue) {
        for (const SceneLine& line : segment.lines) {
            if (line.line_type == "dialogue" || contains_dialogue_marker(line.text)) {
                has_dialogue = true;
                break;
            }
        }
    }
    if (require_dialogue && !has_dialogue) {
        throw std::runtime_error("Narrative body must contain at least one direct dialogue line");
    }
    return segment;
}

NarrativeSegment NarrativeGenerator::inject_fallback_dialogue(NarrativeSegment segment,
                                                              const std::string& prompt_purpose) const {
    if (contains_dialogue_marker(segment.body)) {
        return segment;
    }

    const std::string fallback_dialogue = fallback_dialogue_for(prompt_purpose);
    if (!segment.body.empty() && segment.body.back() != ' ') {
        segment.body += ' ';
    }
    segment.body += fallback_dialogue;
    segment.lines.push_back(SceneLine {"방랑자", "dialogue", fallback_dialogue});

    validate_no_reserved_terms("narrative.body", segment.body);
    return segment;
}

std::string NarrativeGenerator::summarize_event_history(
    const std::vector<GeneratedEvent>& event_history) const {
    std::ostringstream summary;
    summary << "최근 핵심 사건 요약:\n";

    std::size_t start_index = 0;
    if (event_history.size() > 6) {
        start_index = event_history.size() - 6;
    }

    for (std::size_t index = start_index; index < event_history.size(); ++index) {
        const GeneratedEvent& event = event_history[index];
        summary << "- 턴 " << event.event.turn
                << (event.event.is_checkpoint ? " [전환점]" : "")
                << ": " << event.event.title
                << " / " << event.event.description << '\n';
    }
    return summary.str();
}
