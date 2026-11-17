#include "log.h"


namespace brk {

    namespace {

    spdlog::level::level_enum ToSpdlogLevel(LogLevel level) {
        switch (level) {
            case LogLevel::TRACE: return spdlog::level::trace;
            case LogLevel::INFO: return spdlog::level::info;
            case LogLevel::WARN: return spdlog::level::warn;
            case LogLevel::ERROR: return spdlog::level::err;
            case LogLevel::FATAL: return spdlog::level::critical;
        }
        return spdlog::level::off;
    }

    }

    Log::Log(const std::string &name) : name(name) {
        logger = spdlog::stdout_color_mt(name);
        logger->set_pattern("%n: [%H:%M:%S] %^[%L] [%s:%# %!] %v%$");
        logger->set_level(spdlog::level::trace);
    }

    void Log::log(LogLevel level, const std::string &message, const char *file, int line, const char *function) {
        logger->log(spdlog::source_loc{file, line, function}, ToSpdlogLevel(level), message);
    }

    Log *core_logger = new Log("Bedrock");
    Log *client_logger = new Log("Client");
} 