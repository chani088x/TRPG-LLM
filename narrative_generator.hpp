#pragma once

#include "config.hpp"
#include "llm_backend.hpp"
#include "models.hpp"
#include "story_state.hpp"

#include <string>
#include <vector>

class NarrativeGenerator {
public:
    NarrativeGenerator(LLMBackend& llm, const StoryState& story_state, AppConfig config);

    NarrativeSegment generate_prologue(const std::string& player_name,
                                       const std::string& starting_location) const;

    NarrativeSegment generate_checkpoint_story(
        const GeneratedEvent& checkpoint_event,
        const std::vector<GeneratedEvent>& event_history) const;

    NarrativeSegment generate_act_transition(const GeneratedEvent& checkpoint_event) const;

    NarrativeSegment generate_epilogue(const std::vector<GeneratedEvent>& event_history) const;

private:
    std::string build_prompt(const std::string& prompt_purpose,
                             const std::string& extra_context,
                             const std::string& previous_response,
                             const std::string& previous_error) const;
    std::string fallback_dialogue_for(const std::string& prompt_purpose) const;
    NarrativeSegment generate_segment(const std::string& prompt_purpose,
                                      const std::string& extra_context,
                                      bool require_dialogue) const;
    NarrativeSegment parse_and_validate(const std::string& raw_response,
                                        bool require_dialogue) const;
    NarrativeSegment inject_fallback_dialogue(NarrativeSegment segment,
                                              const std::string& prompt_purpose) const;
    std::string summarize_event_history(const std::vector<GeneratedEvent>& event_history) const;

    LLMBackend& llm_;
    const StoryState& story_state_;
    AppConfig config_;
};
