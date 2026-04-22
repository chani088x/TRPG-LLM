#pragma once

#include <string>

namespace app_logging {

void initialize();
void shutdown();

void debug(const std::string& message);
void info(const std::string& message);
void warn(const std::string& message);
void error(const std::string& message);
void debug_block(const std::string& label, const std::string& content);

std::string log_path();

}  // namespace app_logging
