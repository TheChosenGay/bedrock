#pragma once
#include <bedrock/core.h>
#include <string>
// 避免与 libc 中的 brk 函数冲突
#define brk libc_brk
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_sinks.h>
#undef brk


namespace brk {
    
enum class BR_API LogLevel {
    TRACE = 0,
    INFO,
    WARN,
    ERROR,
    FATAL
};

    
class BR_API Log { 
    private:
        std::shared_ptr<spdlog::logger> logger;
        std::string name;
    public:
        Log(const std::string &name);
        void log(LogLevel level, const std::string &message);
};

extern brk::Log *core_logger;
extern brk::Log *client_logger;
}

#define BRK_CORE_TRACE(message) ::brk::core_logger->log(brk::LogLevel::TRACE, message)
#define BRK_CORE_INFO(message)  ::brk::core_logger->log(brk::LogLevel::INFO, message)
#define BRK_CORE_WARN(message)  ::brk::core_logger->log(brk::LogLevel::WARN, message)
#define BRK_CORE_ERROR(message) ::brk::core_logger->log(brk::LogLevel::ERROR, message)
#define BRK_CORE_FATAL(message) ::brk::core_logger->log(brk::LogLevel::FATAL, message)

#define BRK_CLIENT_TRACE(message) ::brk::client_logger->log(brk::LogLevel::TRACE, message)
#define BRK_CLIENT_INFO(message)  ::brk::client_logger->log(brk::LogLevel::INFO, message)
#define BRK_CLIENT_WARN(message)  ::brk::client_logger->log(brk::LogLevel::WARN, message)
#define BRK_CLIENT_ERROR(message) ::brk::client_logger->log(brk::LogLevel::ERROR, message)
#define BRK_CLIENT_FATAL(message) ::brk::client_logger->log(brk::LogLevel::FATAL, message)
