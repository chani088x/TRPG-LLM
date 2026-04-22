#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace simple_json {

class Value {
public:
    using Object = std::map<std::string, Value>;
    using Array = std::vector<Value>;

    Value();
    Value(std::nullptr_t);
    Value(bool value);
    Value(int value);
    Value(long long value);
    Value(double value);
    Value(const char* value);
    Value(std::string value);
    Value(Object value);
    Value(Array value);

    bool is_null() const;
    bool is_bool() const;
    bool is_number() const;
    bool is_string() const;
    bool is_object() const;
    bool is_array() const;

    bool as_bool() const;
    double as_number() const;
    const std::string& as_string() const;
    const Object& as_object() const;
    Object& as_object();
    const Array& as_array() const;
    Array& as_array();

    bool contains(const std::string& key) const;
    const Value& at(const std::string& key) const;
    Value& at(const std::string& key);

    std::string dump(int indent = -1) const;

private:
    std::variant<std::nullptr_t, bool, double, std::string, Object, Array> data_;
};

Value parse(const std::string& text);
std::string escape_string(const std::string& value);

}  // namespace simple_json

