#include "language_policy.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace {

std::string to_ascii_lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return text;
}

bool contains_reserved_term(const std::string& text, const std::string& term) {
    if (term.empty()) {
        return false;
    }
    const std::string lowered_text = to_ascii_lower(text);
    const std::string lowered_term = to_ascii_lower(term);
    return lowered_text.find(lowered_term) != std::string::npos;
}

}  // namespace

const std::vector<std::string>& reserved_system_terms() {
    static const std::vector<std::string> terms {
        "Act",
        "act",
        "체크포인트",
        "checkpoint",
        "스토리 상태",
        "열린 떡밥",
        "해결된 떡밥",
        "장기 목표",
        "현재 Act",
        "Act 목표",
        "현재 압박",
        "세계 전제",
        "플레이어 역할",
        "메타 정보",
        "시스템 언어",
        "스토리 진행"
    };
    return terms;
}

std::string joined_reserved_terms() {
    std::ostringstream out;
    const auto& terms = reserved_system_terms();
    for (std::size_t i = 0; i < terms.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << terms[i];
    }
    return out.str();
}

void validate_no_reserved_terms(const std::string& field_name, const std::string& text) {
    for (const std::string& term : reserved_system_terms()) {
        if (contains_reserved_term(text, term)) {
            throw std::runtime_error(
                "Forbidden system language found in " + field_name + ": " + term);
        }
    }
}
