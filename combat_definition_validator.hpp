#pragma once

#include "models.hpp"

#include <string>
#include <vector>

struct CombatDefinitionValidationResult {
    EncounterDefinition encounter;
    std::vector<std::string> repairs;
};

class CombatDefinitionValidator {
public:
    CombatDefinitionValidationResult validate_and_repair(EncounterDefinition encounter) const;
};
