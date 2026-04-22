#include "event_semantic_validator.hpp"

SemanticValidationResult EventSemanticValidator::validate_and_repair(GeneratedEvent generated_event) const {
    std::vector<std::string> repairs;
    repair_event_category(generated_event, repairs);
    repair_event_subtype(generated_event, repairs);

    SemanticValidationResult result;
    result.event = std::move(generated_event);
    result.repairs = std::move(repairs);
    return result;
}

void EventSemanticValidator::repair_event_category(GeneratedEvent& generated_event,
                                                   std::vector<std::string>& repairs) const {
    if (generated_event.encounter.has_value() && generated_event.event.category != "combat") {
        repairs.push_back("event.category를 'combat'으로 보정했습니다.");
        generated_event.event.category = "combat";
        return;
    }

    if (!generated_event.encounter.has_value() && generated_event.event.category == "combat") {
        repairs.push_back("encounter 정의가 없어 event.category를 'non_combat'으로 보정했습니다.");
        generated_event.event.category = "non_combat";
    }
}

void EventSemanticValidator::repair_event_subtype(GeneratedEvent& generated_event,
                                                  std::vector<std::string>& repairs) const {
    if (generated_event.encounter.has_value() && generated_event.event.subtype != "monster") {
        repairs.push_back("encounter 정의와 맞추기 위해 event.subtype을 'monster'로 보정했습니다.");
        generated_event.event.subtype = "monster";
        return;
    }

    if (!generated_event.encounter.has_value() && generated_event.event.subtype == "monster") {
        repairs.push_back("encounter 정의가 없어 event.subtype을 'discovery'로 보정했습니다.");
        generated_event.event.subtype = "discovery";
    }
}
