#pragma once

#if defined (_WIN32)
    #if defined (bedrock_EXPORTS)
        #define BR_API __declspec(dllexport)
    #else
        #define BR_API __declspec(dllimport)
    #endif
#else
    #define BR_API __attribute__((visibility("default")))
#endif

#if defined(_MSC_VER)
    #define BRK_DEBUG_BREAK() __debugbreak()
#elif defined(__has_builtin) && __has_builtin(__builtin_debugtrap)
    #define BRK_DEBUG_BREAK() __builtin_debugtrap()
#else
    #include <csignal>
    #define BRK_DEBUG_BREAK() std::raise(SIGTRAP)
#endif

#define BRK_ASSERT(x, ...)                                      \
    do {                                                        \
        if (!(x)) {                                             \
            BRK_DEBUG_BREAK();                                  \
        }                                                       \
    } while (0)


