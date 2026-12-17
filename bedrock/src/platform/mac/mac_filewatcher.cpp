#include "mac_filewatcher.h"
#include "log.h"

#include <cstring>
#include <filesystem>

namespace brk {

    namespace {

        // FSEvents 的 latency：事件合并窗口，一次保存产生的多个事件会在这个窗口内合并。
        constexpr CFTimeInterval kEventLatency = 0.1;
        // run loop 单次等待上限，用于周期性检查 m_stopRequested。
        constexpr CFTimeInterval kRunLoopTimeout = 0.1;

        std::string CFStringToStdString(CFStringRef cfString) {
            if (!cfString) {
                return {};
            }
            const CFIndex length = CFStringGetLength(cfString);
            const CFIndex maxSize = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8) + 1;
            std::string buffer(static_cast<size_t>(maxSize), '\0');
            if (!CFStringGetCString(cfString, buffer.data(), maxSize, kCFStringEncodingUTF8)) {
                return {};
            }
            buffer.resize(std::strlen(buffer.c_str()));
            return buffer;
        }

        FileChangeType ToChangeType(FSEventStreamEventFlags flags) {
            if (flags & kFSEventStreamEventFlagItemRemoved) {
                return FileChangeType::Delete;
            }
            if (flags & kFSEventStreamEventFlagItemCreated) {
                return FileChangeType::Add;
            }
            return FileChangeType::Modify;
        }

    } // namespace

    MacFileWatcher::MacFileWatcher(const std::string& rootPath) : FileWatcher(rootPath) {
    }

    MacFileWatcher::~MacFileWatcher() {
        Stop();
    }

    void MacFileWatcher::Start() {
        if (m_watchThread.joinable()) {
            return;
        }
        m_stopRequested.store(false, std::memory_order_relaxed);
        m_watchThread = std::thread([this] { WatchLoop(); });
    }

    void MacFileWatcher::Stop() {
        m_stopRequested.store(true, std::memory_order_relaxed);
        if (m_watchThread.joinable()) {
            m_watchThread.join();
        }
    }

    void MacFileWatcher::WatchLoop() {
        namespace fs = std::filesystem;

        std::error_code ec;
        const fs::path root = fs::absolute(fs::path(m_rootPath), ec);
        if (ec || !fs::exists(root, ec)) {
            BRK_CORE_ERROR("FileWatcher: root path does not exist: {}", m_rootPath);
            return;
        }
        const std::string rootPath = root.string();

        CFStringRef cfRoot = CFStringCreateWithCString(kCFAllocatorDefault, rootPath.c_str(), kCFStringEncodingUTF8);
        if (!cfRoot) {
            BRK_CORE_ERROR("FileWatcher: failed to create CFString for {}", rootPath);
            return;
        }
        const void* values[] = { cfRoot };
        CFArrayRef pathsToWatch = CFArrayCreate(kCFAllocatorDefault, values, 1, &kCFTypeArrayCallBacks);
        CFRelease(cfRoot);
        if (!pathsToWatch) {
            BRK_CORE_ERROR("FileWatcher: failed to create paths array for {}", rootPath);
            return;
        }

        FSEventStreamContext context = { 0, this, nullptr, nullptr, nullptr };
        const FSEventStreamCreateFlags flags =
            kFSEventStreamCreateFlagFileEvents |   // 按文件粒度给路径，而不是只给目录
            kFSEventStreamCreateFlagUseCFTypes |   // eventPaths 以 CFArray 传入
            kFSEventStreamCreateFlagNoDefer;       // 第一个事件不等待 latency 立即回调
        FSEventStreamRef stream = FSEventStreamCreate(kCFAllocatorDefault,
                                                      &MacFileWatcher::OnFSEventCallback,
                                                      &context,
                                                      pathsToWatch,
                                                      kFSEventStreamEventIdSinceNow,
                                                      kEventLatency,
                                                      flags);
        CFRelease(pathsToWatch);
        if (!stream) {
            BRK_CORE_ERROR("FileWatcher: failed to create FSEventStream for {}", rootPath);
            return;
        }

        // FSEventStreamScheduleWithRunLoop 在 macOS 13 起被标记为 deprecated，官方建议改用 dispatch queue。
        // 这里已经有一个独立 watcher 线程，用当前线程的 run loop 最直接：Stop 后 join 即可保证回调不再进入。
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        FSEventStreamScheduleWithRunLoop(stream, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
#pragma clang diagnostic pop

        if (!FSEventStreamStart(stream)) {
            BRK_CORE_ERROR("FileWatcher: failed to start FSEventStream for {}", rootPath);
            FSEventStreamInvalidate(stream);
            FSEventStreamRelease(stream);
            return;
        }

        BRK_CORE_INFO("FileWatcher started on {}", rootPath);

        // 事件回调在 CFRunLoopRunInMode 内部、当前线程上执行；
        // 每次最多阻塞 kRunLoopTimeout，然后回来检查停止标志。
        while (!m_stopRequested.load(std::memory_order_relaxed)) {
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, kRunLoopTimeout, false);
        }

        // 清理必须在 watcher 线程上完成，此时已经不会再进入回调。
        FSEventStreamStop(stream);
        FSEventStreamInvalidate(stream);
        FSEventStreamRelease(stream);

        BRK_CORE_INFO("FileWatcher stopped");
    }

    void MacFileWatcher::OnFSEventCallback(ConstFSEventStreamRef,
                                           void* clientCallBackInfo,
                                           size_t numEvents,
                                           void* eventPaths,
                                           const FSEventStreamEventFlags eventFlags[],
                                           const FSEventStreamEventId[]) {
        auto* self = static_cast<MacFileWatcher*>(clientCallBackInfo);
        if (!self) {
            return;
        }

        CFArrayRef paths = static_cast<CFArrayRef>(eventPaths);

        const FSEventStreamEventFlags droppedFlags =
            kFSEventStreamEventFlagMustScanSubDirs |
            kFSEventStreamEventFlagUserDropped |
            kFSEventStreamEventFlagKernelDropped;

        for (size_t i = 0; i < numEvents; ++i) {
            const FSEventStreamEventFlags flags = eventFlags[i];

            if (flags & kFSEventStreamEventFlagRootChanged) {
                BRK_CORE_WARN("FileWatcher: root path changed or was removed: {}", self->m_rootPath);
                continue;
            }

            if (flags & droppedFlags) {
                // 事件被内核/用户态丢弃，个别文件变更已经丢失，需要消费者对整个 root 做一次重扫。
                // 这里推送 root 本身（目录，不是资产文件）作为"需要全量重扫"的信号。
                BRK_CORE_WARN("FileWatcher: events dropped, a full rescan of {} is required", self->m_rootPath);
                self->m_pendingQueue.Push({ self->m_rootPath, FileChangeType::Modify });
                continue;
            }

            // 目录本身的变化不关心（FileEvents 下真实文件会单独发事件）。
            if (flags & kFSEventStreamEventFlagItemIsDir) {
                continue;
            }

            // 不是常规文件（例如 symlink）也先交给消费者判断，保留路径即可。
            CFStringRef cfPath = static_cast<CFStringRef>(CFArrayGetValueAtIndex(paths, static_cast<CFIndex>(i)));
            std::string path = CFStringToStdString(cfPath);
            if (path.empty()) {
                continue;
            }

            // 重命名在 FSEvents 里不一定能可靠区分新旧路径，统一归为 Modify，
            // 由主线程在消费时 stat/查表判断是新增、修改还是删除。
            self->m_pendingQueue.Push({ std::move(path), ToChangeType(flags) });
        }
    }

}
