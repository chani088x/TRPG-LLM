#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

struct TaggedSection {
    std::string name;
    std::map<std::string, std::string> fields;
    std::size_t line = 1;
    std::size_t column = 1;
};

std::vector<TaggedSection> parse_tagged_sections(const std::string& raw_response);

const TaggedSection& require_single_section(const std::vector<TaggedSection>& sections,
                                            const std::string& name);

std::vector<const TaggedSection*> collect_sections(const std::vector<TaggedSection>& sections,
                                                   const std::string& name);

std::string require_field(const TaggedSection& section, const std::string& key);

std::string optional_field(const TaggedSection& section,
                           const std::string& key,
                           const std::string& fallback = "");
