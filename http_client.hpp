#pragma once

#include <string>

class HttpClient {
public:
    std::string post_json(const std::string& url, const std::string& body) const;
};

