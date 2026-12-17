#include "filewatcher.h"
#if defined(__APPLE__)
#include "platform/mac/mac_filewatcher.h"
#endif

namespace brk {

    void FileChangePendingQueue::Push(FileChangeInfo info) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.push_back(std::move(info));
    }

    std::vector<FileChangeInfo> FileChangePendingQueue::Drain() {
        std::vector<FileChangeInfo> changes;
        std::lock_guard<std::mutex> lock(m_mutex);
        changes.swap(m_pending);
        return changes;
    }

    bool FileChangePendingQueue::Empty() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_pending.empty();
    }

    std::vector<FileChangeInfo> FileWatcher::DrainChanges() {
        return m_pendingQueue.Drain();
    }

    FileWatcher* FileWatcher::Create(const std::string& root) {
#if defined(__APPLE__)
        return new MacFileWatcher(root);
#else
        (void)root;
        return nullptr;
#endif
    }

}
