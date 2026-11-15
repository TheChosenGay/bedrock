#include "log.h"


namespace brk {

    Log::Log(const std::string &name) : name(name) {
        logger = spdlog::stdout_logger_mt(name);
        logger->set_pattern("%n: [%H:%M:%S] [%^%L%$] [%s:%#] %v");
        logger->set_level(spdlog::level::trace);
    }

    void Log::log(LogLevel level, const std::string &message) {
        logger->log(spdlog::source_loc{}, static_cast<spdlog::level::level_enum>(level), message);
    }

    Log *core_logger = new Log("Bedrock");
    Log *client_logger = new Log("Client");
} 