#pragma once

#include <string>

std::string normalize_category(std::string value);
std::string normalize_subtype(std::string value);
std::string normalize_item_type(std::string value);
std::string normalize_rarity(std::string value);
std::string normalize_application(std::string value,
                                  const std::string& item_type = "",
                                  const std::string& stat = "",
                                  int delta = 0);
std::string normalize_stat(std::string value);
std::string normalize_role(std::string value);
std::string normalize_temperament(std::string value);
std::string normalize_skill_kind(std::string value);
std::string normalize_skill_target(std::string value);
