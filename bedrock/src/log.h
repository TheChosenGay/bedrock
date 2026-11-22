#pragma once
#include <bedrock/core.h>
#include <string>
#include <type_traits>
#include <utility>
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
        void log(LogLevel level, const char* file, int line, const char* function, spdlog::string_view_t message);

        template<typename... Args, typename = std::enable_if_t<(sizeof...(Args) > 0)>>
        void log(LogLevel level, const char* file, int line, const char* function,
                 spdlog::format_string_t<Args...> fmt, Args&&... args) {
            logger->log(spdlog::source_loc{file, line, function}, ToSpdlogLevel(level), fmt,
                        std::forward<Args>(args)...);
        }
    private:
        static spdlog::level::level_enum ToSpdlogLevel(LogLevel level);
};

extern brk::Log *core_logger;
extern brk::Log *client_logger;
}

#define BRK_LOG(logger, level, ...) \
    (logger)->log(level, __FILE__, __LINE__, __func__, __VA_ARGS__)

#define BRK_CORE_TRACE(...) BRK_LOG(::brk::core_logger, ::brk::LogLevel::TRACE, __VA_ARGS__)
#define BRK_CORE_INFO(...) BRK_LOG(::brk::core_logger, ::brk::LogLevel::INFO, __VA_ARGS__)
#define BRK_CORE_WARN(...) BRK_LOG(::brk::core_logger, ::brk::LogLevel::WARN, __VA_ARGS__)
#define BRK_CORE_ERROR(...) BRK_LOG(::brk::core_logger, ::brk::LogLevel::ERROR, __VA_ARGS__)
#define BRK_CORE_FATAL(...) BRK_LOG(::brk::core_logger, ::brk::LogLevel::FATAL, __VA_ARGS__)

#define BRK_CLIENT_TRACE(...) BRK_LOG(::brk::client_logger, ::brk::LogLevel::TRACE, __VA_ARGS__)
#define BRK_CLIENT_INFO(...)  BRK_LOG(::brk::client_logger, ::brk::LogLevel::INFO, __VA_ARGS__)
#define BRK_CLIENT_WARN(...)  BRK_LOG(::brk::client_logger, ::brk::LogLevel::WARN, __VA_ARGS__)
#define BRK_CLIENT_ERROR(...) BRK_LOG(::brk::client_logger, ::brk::LogLevel::ERROR, __VA_ARGS__)
#define BRK_CLIENT_FATAL(...) BRK_LOG(::brk::client_logger, ::brk::LogLevel::FATAL, __VA_ARGS__)
