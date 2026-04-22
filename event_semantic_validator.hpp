#pragma once

#include "models.hpp"

#include <string>
#include <vector>

struct SemanticValidationResult {
    GeneratedEvent event;
    std::vector<std::string> repairs;
};

class EventSemanticValidator {
public:
    SemanticValidationResult validate_and_repair(GeneratedEvent generated_event) const;

private:
    void repair_event_category(GeneratedEvent& generated_event, std::vector<std::string>& repairs) const;
    void repair_event_subtype(GeneratedEvent& generated_event, std::vector<std::string>& repairs) const;
};
