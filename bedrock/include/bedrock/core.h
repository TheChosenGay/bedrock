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


