#include "tagged_parser.hpp"

#include "peglib_compat.hpp"

#include <any>
#include <algorithm>
#include <cctype>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct ParsedField {
    std::string key;
    std::string value;
};

struct ParsedTagName {
    std::string value;
    std::size_t line = 1;
    std::size_t column = 1;
};

std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }

    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string to_lower_ascii(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

std::string normalize_inline_text(const std::string& text) {
    std::string normalized;
    normalized.reserve(text.size());

    bool previous_space = false;
    for (const char raw : text) {
        const char current = (raw == '\n' || raw == '\r' || raw == '\t') ? ' ' : raw;
        if (std::isspace(static_cast<unsigned char>(current)) != 0) {
            if (!previous_space) {
                normalized.push_back(' ');
                previous_space = true;
            }
            continue;
        }
        normalized.push_back(current);
        previous_space = false;
    }
    return trim(normalized);
}

peg::parser build_parser() {
    peg::parser parser(R"(
ROOT <- _ SECTION*
SECTION <- OPEN_TAG FIELD* CLOSE_TAG _
OPEN_TAG <- '[' < [A-Za-z_][A-Za-z0-9_]* > ']' EOL*
CLOSE_TAG <- '[' '/' < [A-Za-z_][A-Za-z0-9_]* > ']' EOL*
FIELD <- < [A-Za-z_][A-Za-z0-9_]* > _ SEP _ < (!EOL .)+ > EOL*
SEP <- '=' / ':'
EOL <- '\r\n' / '\n' / '\r'
_ <- ([ \t] / EOL)*
)");
    if (!parser) {
        throw std::runtime_error("Failed to initialize tagged output grammar");
    }

    parser["OPEN_TAG"] = [](const peg::SemanticValues& values) -> std::any {
        const auto [line, column] = values.line_info();
        return ParsedTagName {to_lower_ascii(trim(values.token_to_string())), line, column};
    };

    parser["CLOSE_TAG"] = [](const peg::SemanticValues& values) -> std::any {
        const auto [line, column] = values.line_info();
        return ParsedTagName {to_lower_ascii(trim(values.token_to_string())), line, column};
    };

    parser["FIELD"] = [](const peg::SemanticValues& values) -> std::any {
        if (values.tokens.size() != 2) {
            throw std::runtime_error("Malformed field inside tagged output");
        }

        ParsedField field;
        field.key = to_lower_ascii(trim(std::string(values.tokens[0])));
        field.value = normalize_inline_text(std::string(values.tokens[1]));
        if (field.key.empty() || field.value.empty()) {
            throw std::runtime_error("Empty key or value inside tagged block");
        }
        return field;
    };

    parser["SECTION"] = [](const peg::SemanticValues& values) -> std::any {
        std::optional<ParsedTagName> opening_tag;
        std::optional<ParsedTagName> closing_tag;
        TaggedSection section;

        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto* tag = std::any_cast<ParsedTagName>(&values[index])) {
                if (!opening_tag.has_value()) {
                    opening_tag = *tag;
                } else {
                    closing_tag = *tag;
                }
                continue;
            }
            if (const auto* field = std::any_cast<ParsedField>(&values[index])) {
                section.fields[field->key] = field->value;
            }
        }

        if (!opening_tag.has_value() || !closing_tag.has_value()) {
            throw std::runtime_error("Malformed tagged section");
        }
        if (opening_tag->value != closing_tag->value) {
            throw std::runtime_error("Mismatched closing tag: [/" + closing_tag->value +
                                     "] for [" + opening_tag->value + "] at line " +
                                     std::to_string(closing_tag->line));
        }

        section.name = opening_tag->value;
        section.line = opening_tag->line;
        section.column = opening_tag->column;
        return section;
    };

    parser["ROOT"] = [](const peg::SemanticValues& values) -> std::any {
        std::vector<TaggedSection> sections;
        sections.reserve(values.size());

        for (std::size_t index = 0; index < values.size(); ++index) {
            if (const auto* section = std::any_cast<TaggedSection>(&values[index])) {
                sections.push_back(*section);
            }
        }
        return sections;
    };

    return parser;
}

}  // namespace

std::vector<TaggedSection> parse_tagged_sections(const std::string& raw_response) {
    peg::parser parser = build_parser();

    std::size_t error_line = 0;
    std::size_t error_column = 0;
    std::string error_message;
    parser.set_logger([&](std::size_t line, std::size_t column, const std::string& message) {
        error_line = line;
        error_column = column;
        error_message = message;
    });

    std::vector<TaggedSection> sections;
    if (!parser.parse(raw_response, sections)) {
        if (error_message.empty()) {
            error_message = "Malformed tagged output";
        }
        throw std::runtime_error("Tagged parser error at line " + std::to_string(error_line) +
                                 ", column " + std::to_string(error_column) + ": " +
                                 error_message);
    }

    return sections;
}

const TaggedSection& require_single_section(const std::vector<TaggedSection>& sections,
                                            const std::string& name) {
    const std::string lowered = to_lower_ascii(name);
    const TaggedSection* match = nullptr;

    for (const TaggedSection& section : sections) {
        if (section.name != lowered) {
            continue;
        }
        if (match != nullptr) {
            throw std::runtime_error("Duplicate required section: [" + name + "]");
        }
        match = &section;
    }

    if (match == nullptr) {
        throw std::runtime_error("Missing required section: [" + name + "]");
    }
    return *match;
}

std::vector<const TaggedSection*> collect_sections(const std::vector<TaggedSection>& sections,
                                                   const std::string& name) {
    const std::string lowered = to_lower_ascii(name);
    std::vector<const TaggedSection*> matches;

    for (const TaggedSection& section : sections) {
        if (section.name == lowered) {
            matches.push_back(&section);
        }
    }
    return matches;
}

std::string require_field(const TaggedSection& section, const std::string& key) {
    const auto it = section.fields.find(to_lower_ascii(key));
    if (it == section.fields.end()) {
        throw std::runtime_error("Missing field '" + key + "' in [" + section.name + "] block");
    }
    return it->second;
}

std::string optional_field(const TaggedSection& section,
                           const std::string& key,
                           const std::string& fallback) {
    const auto it = section.fields.find(to_lower_ascii(key));
    if (it == section.fields.end()) {
        return fallback;
    }
    return it->second;
}
