#include "simple_json.hpp"

#include <cctype>
#include <iomanip>
#include <sstream>
#include <string_view>

namespace simple_json {

namespace {

[[noreturn]] void json_error(const std::string& message, std::size_t position) {
    throw std::runtime_error("JSON parse error at position " + std::to_string(position) + ": " + message);
}

void append_utf8(std::string& out, unsigned int codepoint) {
    if (codepoint <= 0x7F) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

class Parser {
public:
    explicit Parser(std::string_view input) : input_(input) {}

    Value parse() {
        skip_whitespace();
        Value value = parse_value();
        skip_whitespace();
        if (!eof()) {
            json_error("unexpected trailing characters", pos_);
        }
        return value;
    }

private:
    Value parse_value() {
        skip_whitespace();
        if (eof()) {
            json_error("unexpected end of input", pos_);
        }

        const char current = peek();
        if (current == '{') {
            return parse_object();
        }
        if (current == '[') {
            return parse_array();
        }
        if (current == '"') {
            return Value(parse_string_literal());
        }
        if (current == 't') {
            consume_literal("true");
            return Value(true);
        }
        if (current == 'f') {
            consume_literal("false");
            return Value(false);
        }
        if (current == 'n') {
            consume_literal("null");
            return Value(nullptr);
        }
        if (current == '-' || std::isdigit(static_cast<unsigned char>(current)) != 0) {
            return parse_number();
        }

        json_error("unexpected token", pos_);
    }

    Value parse_object() {
        expect('{');
        Value::Object object;
        skip_whitespace();
        if (consume('}')) {
            return Value(object);
        }

        while (true) {
            skip_whitespace();
            if (peek() != '"') {
                json_error("expected string key", pos_);
            }
            std::string key = parse_string_literal();
            skip_whitespace();
            expect(':');
            skip_whitespace();
            object.emplace(std::move(key), parse_value());
            skip_whitespace();
            if (consume('}')) {
                break;
            }
            expect(',');
        }
        return Value(object);
    }

    Value parse_array() {
        expect('[');
        Value::Array array;
        skip_whitespace();
        if (consume(']')) {
            return Value(array);
        }

        while (true) {
            skip_whitespace();
            array.push_back(parse_value());
            skip_whitespace();
            if (consume(']')) {
                break;
            }
            expect(',');
        }
        return Value(array);
    }

    Value parse_number() {
        const std::size_t start = pos_;
        if (peek() == '-') {
            advance();
        }
        if (eof()) {
            json_error("unexpected end of number", pos_);
        }
        if (peek() == '0') {
            advance();
        } else {
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
                advance();
            }
        }
        if (!eof() && peek() == '.') {
            advance();
            if (eof() || std::isdigit(static_cast<unsigned char>(peek())) == 0) {
                json_error("invalid fractional part", pos_);
            }
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
                advance();
            }
        }
        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            advance();
            if (!eof() && (peek() == '+' || peek() == '-')) {
                advance();
            }
            if (eof() || std::isdigit(static_cast<unsigned char>(peek())) == 0) {
                json_error("invalid exponent", pos_);
            }
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
                advance();
            }
        }
        const std::string number_text(input_.substr(start, pos_ - start));
        return Value(std::stod(number_text));
    }

    std::string parse_string_literal() {
        expect('"');
        std::string output;
        while (!eof()) {
            const char current = next();
            if (current == '"') {
                return output;
            }
            if (current == '\\') {
                if (eof()) {
                    json_error("unterminated escape sequence", pos_);
                }
                const char escaped = next();
                switch (escaped) {
                    case '"':
                    case '\\':
                    case '/':
                        output.push_back(escaped);
                        break;
                    case 'b':
                        output.push_back('\b');
                        break;
                    case 'f':
                        output.push_back('\f');
                        break;
                    case 'n':
                        output.push_back('\n');
                        break;
                    case 'r':
                        output.push_back('\r');
                        break;
                    case 't':
                        output.push_back('\t');
                        break;
                    case 'u': {
                        if (remaining() < 4) {
                            json_error("invalid unicode escape", pos_);
                        }
                        unsigned int codepoint = 0;
                        for (int i = 0; i < 4; ++i) {
                            const char hex = next();
                            codepoint <<= 4;
                            if (hex >= '0' && hex <= '9') {
                                codepoint += static_cast<unsigned int>(hex - '0');
                            } else if (hex >= 'a' && hex <= 'f') {
                                codepoint += static_cast<unsigned int>(hex - 'a' + 10);
                            } else if (hex >= 'A' && hex <= 'F') {
                                codepoint += static_cast<unsigned int>(hex - 'A' + 10);
                            } else {
                                json_error("invalid unicode escape", pos_);
                            }
                        }
                        append_utf8(output, codepoint);
                        break;
                    }
                    default:
                        json_error("invalid escape character", pos_);
                }
            } else {
                output.push_back(current);
            }
        }
        json_error("unterminated string literal", pos_);
    }

    void consume_literal(const std::string& literal) {
        for (const char expected : literal) {
            if (eof() || next() != expected) {
                json_error("invalid literal", pos_);
            }
        }
    }

    void skip_whitespace() {
        while (!eof() && std::isspace(static_cast<unsigned char>(peek())) != 0) {
            advance();
        }
    }

    void expect(char expected) {
        if (eof() || next() != expected) {
            json_error(std::string("expected '") + expected + "'", pos_);
        }
    }

    bool consume(char expected) {
        if (!eof() && peek() == expected) {
            advance();
            return true;
        }
        return false;
    }

    char peek() const {
        if (eof()) {
            json_error("unexpected end of input", pos_);
        }
        return input_[pos_];
    }

    char next() {
        if (eof()) {
            json_error("unexpected end of input", pos_);
        }
        return input_[pos_++];
    }

    void advance() {
        ++pos_;
    }

    bool eof() const {
        return pos_ >= input_.size();
    }

    std::size_t remaining() const {
        return input_.size() - pos_;
    }

    std::string_view input_;
    std::size_t pos_ = 0;
};

void dump_impl(const Value& value, std::ostringstream& out, int indent, int depth) {
    const auto write_indent = [&](int current_depth) {
        if (indent <= 0) {
            return;
        }
        out << '\n';
        for (int i = 0; i < current_depth * indent; ++i) {
            out << ' ';
        }
    };

    if (value.is_null()) {
        out << "null";
        return;
    }
    if (value.is_bool()) {
        out << (value.as_bool() ? "true" : "false");
        return;
    }
    if (value.is_number()) {
        out << std::setprecision(15) << value.as_number();
        return;
    }
    if (value.is_string()) {
        out << '"' << escape_string(value.as_string()) << '"';
        return;
    }
    if (value.is_array()) {
        out << '[';
        const auto& array = value.as_array();
        for (std::size_t i = 0; i < array.size(); ++i) {
            if (i > 0) {
                out << ',';
            }
            write_indent(depth + 1);
            dump_impl(array[i], out, indent, depth + 1);
        }
        if (!array.empty() && indent > 0) {
            write_indent(depth);
        }
        out << ']';
        return;
    }

    out << '{';
    const auto& object = value.as_object();
    std::size_t index = 0;
    for (const auto& [key, child] : object) {
        if (index++ > 0) {
            out << ',';
        }
        write_indent(depth + 1);
        out << '"' << escape_string(key) << '"';
        out << (indent > 0 ? ": " : ":");
        dump_impl(child, out, indent, depth + 1);
    }
    if (!object.empty() && indent > 0) {
        write_indent(depth);
    }
    out << '}';
}

}  // namespace

Value::Value() : data_(nullptr) {}
Value::Value(std::nullptr_t) : data_(nullptr) {}
Value::Value(bool value) : data_(value) {}
Value::Value(int value) : data_(static_cast<double>(value)) {}
Value::Value(long long value) : data_(static_cast<double>(value)) {}
Value::Value(double value) : data_(value) {}
Value::Value(const char* value) : data_(std::string(value)) {}
Value::Value(std::string value) : data_(std::move(value)) {}
Value::Value(Object value) : data_(std::move(value)) {}
Value::Value(Array value) : data_(std::move(value)) {}

bool Value::is_null() const { return std::holds_alternative<std::nullptr_t>(data_); }
bool Value::is_bool() const { return std::holds_alternative<bool>(data_); }
bool Value::is_number() const { return std::holds_alternative<double>(data_); }
bool Value::is_string() const { return std::holds_alternative<std::string>(data_); }
bool Value::is_object() const { return std::holds_alternative<Object>(data_); }
bool Value::is_array() const { return std::holds_alternative<Array>(data_); }

bool Value::as_bool() const {
    if (!is_bool()) { throw std::runtime_error("JSON value is not a bool"); }
    return std::get<bool>(data_);
}

double Value::as_number() const {
    if (!is_number()) { throw std::runtime_error("JSON value is not a number"); }
    return std::get<double>(data_);
}

const std::string& Value::as_string() const {
    if (!is_string()) { throw std::runtime_error("JSON value is not a string"); }
    return std::get<std::string>(data_);
}

const Value::Object& Value::as_object() const {
    if (!is_object()) { throw std::runtime_error("JSON value is not an object"); }
    return std::get<Object>(data_);
}

Value::Object& Value::as_object() {
    if (!is_object()) { throw std::runtime_error("JSON value is not an object"); }
    return std::get<Object>(data_);
}

const Value::Array& Value::as_array() const {
    if (!is_array()) { throw std::runtime_error("JSON value is not an array"); }
    return std::get<Array>(data_);
}

Value::Array& Value::as_array() {
    if (!is_array()) { throw std::runtime_error("JSON value is not an array"); }
    return std::get<Array>(data_);
}

bool Value::contains(const std::string& key) const {
    if (!is_object()) {
        return false;
    }
    return as_object().find(key) != as_object().end();
}

const Value& Value::at(const std::string& key) const { return as_object().at(key); }
Value& Value::at(const std::string& key) { return as_object().at(key); }

std::string Value::dump(int indent) const {
    std::ostringstream out;
    dump_impl(*this, out, indent, 0);
    return out.str();
}

Value parse(const std::string& text) {
    Parser parser(text);
    return parser.parse();
}

std::string escape_string(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
            case '"':
                out << "\\\"";
                break;
            case '\\':
                out << "\\\\";
                break;
            case '\b':
                out << "\\b";
                break;
            case '\f':
                out << "\\f";
                break;
            case '\n':
                out << "\\n";
                break;
            case '\r':
                out << "\\r";
                break;
            case '\t':
                out << "\\t";
                break;
            default:
                if (ch < 0x20) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(ch) << std::dec << std::setfill(' ');
                } else {
                    out << static_cast<char>(ch);
                }
                break;
        }
    }
    return out.str();
}

}  // namespace simple_json
