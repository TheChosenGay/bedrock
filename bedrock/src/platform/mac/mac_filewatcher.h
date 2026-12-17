#pragma once

// CoreServices 会间接引入声明了 C 函数 brk 的系统头，与 namespace brk 冲突；
// 沿用 log.h 的做法，在包含期间把该符号改名。
#define brk libc_brk
#include <CoreServices/CoreServices.h>
#undef brk

#include "asset/filewatcher.h"
#include <atomic>

namespace brk {

    class MacFileWatcher : public FileWatcher {
    public:
        explicit MacFileWatcher(const std::string& rootPath);
        virtual void Start() override;
        virtual void Stop() override;
        virtual ~MacFileWatcher();

    private:
        void WatchLoop();
        static void OnFSEventCallback(ConstFSEventStreamRef streamRef,
                                      void* clientCallBackInfo,
                                      size_t numEvents,
                                      void* eventPaths,
                                      const FSEventStreamEventFlags eventFlags[],
                                      const FSEventStreamEventId eventIds[]);

        std::atomic<bool> m_stopRequested{false};
    };

}
