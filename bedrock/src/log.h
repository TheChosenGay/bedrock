#pragma once
#include <bedrock/core.h>
#include <string>
// 避免与 libc 中的 brk 函数冲突
#define brk libc_brk
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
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
        void log(LogLevel level, const std::string &message, const char *file, int line, const char *function);
};

extern brk::Log *core_logger;
extern brk::Log *client_logger;
}

#define BRK_LOG(logger, level, message) \
    (logger)->log(level, message, __FILE__, __LINE__, __func__)

#define BRK_CORE_TRACE(message) BRK_LOG(::brk::core_logger, ::brk::LogLevel::TRACE, message)
#define BRK_CORE_INFO(message)  BRK_LOG(::brk::core_logger, ::brk::LogLevel::INFO, message)
#define BRK_CORE_WARN(message)  BRK_LOG(::brk::core_logger, ::brk::LogLevel::WARN, message)
#define BRK_CORE_ERROR(message) BRK_LOG(::brk::core_logger, ::brk::LogLevel::ERROR, message)
#define BRK_CORE_FATAL(message) BRK_LOG(::brk::core_logger, ::brk::LogLevel::FATAL, message)

#define BRK_CLIENT_TRACE(message) BRK_LOG(::brk::client_logger, ::brk::LogLevel::TRACE, message)
#define BRK_CLIENT_INFO(message)  BRK_LOG(::brk::client_logger, ::brk::LogLevel::INFO, message)
#define BRK_CLIENT_WARN(message)  BRK_LOG(::brk::client_logger, ::brk::LogLevel::WARN, message)
#define BRK_CLIENT_ERROR(message) BRK_LOG(::brk::client_logger, ::brk::LogLevel::ERROR, message)
#define BRK_CLIENT_FATAL(message) BRK_LOG(::brk::client_logger, ::brk::LogLevel::FATAL, message)
