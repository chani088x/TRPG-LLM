#pragma once

#include <string>
#include <vector>

const std::vector<std::string>& reserved_system_terms();
std::string joined_reserved_terms();
void validate_no_reserved_terms(const std::string& field_name, const std::string& text);

