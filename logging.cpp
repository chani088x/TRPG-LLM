#include "logging.hpp"

#define SPDLOG_HEADER_ONLY
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>

#include <filesystem>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>

namespace {

std::shared_ptr<spdlog::logger> ensure_logger() {
    static std::once_flag once;
    static std::shared_ptr<spdlog::logger> logger;

    std::call_once(once, []() {
        const std::filesystem::path logs_dir = std::filesystem::current_path() / "logs";
        std::filesystem::create_directories(logs_dir);

        const std::filesystem::path log_file = logs_dir / "debug.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_file.string(), true);

        logger = std::make_shared<spdlog::logger>("llm_trpg", sink);
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        logger->set_level(spdlog::level::debug);
        logger->flush_on(spdlog::level::debug);
        spdlog::register_logger(logger);
    });

    return logger;
}

}  // namespace

namespace app_logging {

void initialize() {
    ensure_logger();
}

void shutdown() {
    spdlog::shutdown();
}

void debug(const std::string& message) {
    ensure_logger()->debug(message);
}

void info(const std::string& message) {
    ensure_logger()->info(message);
}

void warn(const std::string& message) {
    ensure_logger()->warn(message);
}

void error(const std::string& message) {
    ensure_logger()->error(message);
}

void debug_block(const std::string& label, const std::string& content) {
    ensure_logger()->debug("[{}]\n{}", label, content);
}

std::string log_path() {
    const std::filesystem::path path = std::filesystem::current_path() / "logs" / "debug.log";
    return path.string();
}

}  // namespace app_logging
