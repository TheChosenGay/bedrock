#pragma once
#include <mutex>
#include <string>
#include <thread>
#include <vector>


namespace brk{

enum class FileWatchPlatformType {
    Mac,
    Windows,
    Linux
};

enum class FileChangeType {
    Add,
    Modify,
    Delete,
};

struct FileChangeInfo {
    std::string path;
    FileChangeType type;
};

// 生产者（watcher 线程）Push，消费者（主线程）Drain，唯一跨线程共享的数据结构。
class FileChangePendingQueue {
public:
    void Push(FileChangeInfo info);
    // 取走当前所有变更，返回后队列为空；锁只覆盖 swap，不覆盖后续处理。
    std::vector<FileChangeInfo> Drain();
    bool Empty() const;
private:
    mutable std::mutex m_mutex;
    std::vector<FileChangeInfo> m_pending;
};


class FileWatcher {
public:
    explicit FileWatcher(const std::string& rootPath) : m_rootPath(rootPath) {}
    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual ~FileWatcher() = default;
    // 在主线程每帧调用，取出本帧累积的文件变更。
    std::vector<FileChangeInfo> DrainChanges();
    static FileWatcher* Create(const std::string& root);
protected:
    std::string m_rootPath;
    std::thread m_watchThread;
    FileChangePendingQueue m_pendingQueue;
};

}
