#pragma once

#include "combat_definition_validator.hpp"
#include "config.hpp"
#include "context_builder.hpp"
#include "event_semantic_validator.hpp"
#include "knowledge_graph.hpp"
#include "llm_backend.hpp"
#include "models.hpp"
#include "simple_json.hpp"
#include "story_state.hpp"

#include <string>
#include <vector>

class EventGenerator {
public:
    EventGenerator(LLMBackend& llm,
                   const KnowledgeGraph& graph,
                   const StoryState& story_state,
                   const ContextBuilder& context_builder,
                   AppConfig config);

    GeneratedEvent generate(int turn,
                            int roll,
                            const std::string& player_id,
                            const std::string& location_id) const;

private:
    std::string build_prompt(int turn,
                             int roll,
                             bool checkpoint,
                             const std::string& story_text,
                             const std::string& context_text,
                             const std::string& previous_response,
                             const std::string& previous_error) const;
    GeneratedEvent parse_response(const std::string& raw_response,
                                  bool checkpoint,
                                  int turn,
                                  int roll) const;

    LLMBackend& llm_;
    const KnowledgeGraph& graph_;
    const StoryState& story_state_;
    const ContextBuilder& context_builder_;
    AppConfig config_;
    EventSemanticValidator semantic_validator_;
    CombatDefinitionValidator combat_definition_validator_;
};
