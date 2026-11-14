#pragma once

// 处理平台导出差异
#if defined(_WIN32)
    #if defined(bedrock_EXPORTS)
        #define BD_API __declspec(dllexport) 
    #else
        #defined BD_API __declspec(dllimport)
    #endif
#else
    #define BD_API __attribute__((visibility("default")))
#endif

namespace bedrock {
    BD_API int run();
}