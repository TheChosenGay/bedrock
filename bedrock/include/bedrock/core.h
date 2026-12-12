#pragma once
#include<memory>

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


// 所有权类型定义
template<typename T>
using Scope = std::unique_ptr<T>;


template<typename T, typename ...Args> // 所有权类型定义rgs
constexpr Scope<T> CreateScope(Args... args) {
    return std::make_unique<T>(args...);
}

template<typename T>
using Ref = std::shared_ptr<T>;

// constexpr  & if constexpr

template<typename T, typename ...Args>
constexpr Ref<T> CreateRef(Args... args) {
    return std::make_shared<T>(args...);
}


