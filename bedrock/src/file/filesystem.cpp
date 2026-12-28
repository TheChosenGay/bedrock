#include "filesystem.h"
#include "log.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace brk {
    namespace {

        namespace fs = std::filesystem;



        bool EndsWith(const std::string& str, const std::string& suffix) {
            return str.size() >= suffix.size() &&
                   str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        std::string Trim(const std::string& str) {
            const char* whitespace = " \t\r\n";
            const size_t begin = str.find_first_not_of(whitespace);
            if (begin == std::string::npos) {
                return {};
            }
            const size_t end = str.find_last_not_of(whitespace);
            return str.substr(begin, end - begin + 1);
        }

        bool ParseUInt64(const std::string& str, uint64_t& out) {
            if (str.empty()) {
                return false;
            }
            uint64_t value = 0;
            const auto result = std::from_chars(str.data(), str.data() + str.size(), value);
            if (result.ec != std::errc() || result.ptr != str.data() + str.size()) {
                return false;
            }
            out = value;
            return true;
        }

        fs::path NormalizeToPath(const std::string& path) {
            std::error_code ec;
            fs::path normalized = fs::weakly_canonical(fs::path(path), ec);
            if (ec) {
                normalized = fs::path(path).lexically_normal();
            }
            return normalized;
        }

    } // namespace

    // ---- FileList ----

    FileList::Iterator::Iterator(const std::string& path, bool recursive)
        : m_recursive(recursive) {
        std::error_code ec;
        m_it = fs::recursive_directory_iterator(path, fs::directory_options::skip_permission_denied, ec);
        if (ec) {
            BRK_CORE_ERROR("FileList: failed to open directory {}: {}", path, ec.message());
            // 保持 end 状态，循环一次都不执行。
            m_it = fs::recursive_directory_iterator();
            return;
        }
        AdvanceToValidFile();
    }

    const std::string& FileList::Iterator::operator*() const {
        return m_current;
    }

    bool FileList::Iterator::Step() {
        // 非递归模式：在推进前禁止进入当前目录项（若是目录），等价于只遍历第一层。
        if (!m_recursive) {
            m_it.disable_recursion_pending();
        }
        std::error_code ec;
        m_it.increment(ec);
        if (ec) {
            BRK_CORE_ERROR("FileList: failed to iterate directory: {}", ec.message());
            m_it = fs::recursive_directory_iterator();
            return false;
        }
        return m_it != fs::recursive_directory_iterator();
    }

    void FileList::Iterator::AdvanceToValidFile() {
        while (m_it != fs::recursive_directory_iterator()) {
            std::error_code ec;
            if (m_it->is_regular_file(ec) && !ec) {
                const std::string path = m_it->path().generic_string();
                if (!FileSystem::IsMetaFile(path) && !FileSystem::IsTempFile(path)) {
                    m_current = path;
                    return;
                }
            }
            if (!Step()) {
                break;
            }
        }
        m_current.clear();
    }

    FileList::Iterator& FileList::Iterator::operator++() {
        if (m_it != fs::recursive_directory_iterator()) {
            Step();
        }
        AdvanceToValidFile();
        return *this;
    }

    bool FileList::Iterator::operator==(const Iterator& other) const {
        return m_it == other.m_it;
    }

    bool FileList::Iterator::operator!=(const Iterator& other) const {
        return !(*this == other);
    }

    FileList::Iterator FileList::begin() const {
        return Iterator(m_path, m_recursive);
    }

    FileList::Iterator FileList::end() const {
        return Iterator();
    }

    // ---- 路径 ----

    std::string FileSystem::NormalizePath(const std::string& path) {
        if (path.empty()) {
            return {};
        }
        return NormalizeToPath(path).string();
    }

    std::string FileSystem::ToRelativeToRoot(const std::string& absPath, const std::string& root) {
        if (absPath.empty() || root.empty()) {
            return {};
        }
        const fs::path path = NormalizeToPath(absPath);
        const fs::path base = NormalizeToPath(root);
        const fs::path relative = path.lexically_relative(base);
        if (relative.empty()) {
            return {};
        }
        for (const auto& part : relative) {
            if (part == "..") {
                return {};
            }
        }
        return relative.generic_string();
    }

    // ---- 基础操作 ----

    bool FileSystem::Exists(const std::string& path) {
        if (path.empty()) {
            return false;
        }
        std::error_code ec;
        const bool exists = fs::exists(path, ec);
        return !ec && exists;
    }

    bool FileSystem::IsDirectory(const std::string& path) {
        if (path.empty()) {
            return false;
        }
        std::error_code ec;
        const bool isDir = fs::is_directory(path, ec);
        return !ec && isDir;
    }

    bool FileSystem::IsRegularFile(const std::string& path) {
        if (path.empty()) {
            return false;
        }
        std::error_code ec;
        const bool isFile = fs::is_regular_file(path, ec);
        return !ec && isFile;
    }

    bool FileSystem::ReadFile(const std::string& path, std::string& out) {
        if (path.empty()) {
            BRK_CORE_ERROR("FileSystem: ReadFile called with empty path");
            return false;
        }
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            BRK_CORE_ERROR("FileSystem: failed to open file for reading: {}", path);
            return false;
        }
        const std::streampos end = file.tellg();
        if (end < 0) {
            BRK_CORE_ERROR("FileSystem: failed to get file size: {}", path);
            return false;
        }
        const std::streamsize size = static_cast<std::streamsize>(end);
        out.resize(static_cast<size_t>(size));
        file.seekg(0, std::ios::beg);
        if (size > 0 && !file.read(out.data(), size)) {
            BRK_CORE_ERROR("FileSystem: failed to read file: {}", path);
            out.clear();
            return false;
        }
        return true;
    }

    bool FileSystem::WriteFile(const std::string& path, const std::string& content, bool atomic) {
        if (path.empty()) {
            BRK_CORE_ERROR("FileSystem: WriteFile called with empty path");
            return false;
        }

        if (!atomic) {
            std::ofstream file(path, std::ios::binary | std::ios::trunc);
            if (!file) {
                BRK_CORE_ERROR("FileSystem: failed to open file for writing: {}", path);
                return false;
            }
            if (!content.empty()) {
                file.write(content.data(), static_cast<std::streamsize>(content.size()));
            }
            file.flush();
            if (!file) {
                BRK_CORE_ERROR("FileSystem: failed to write file: {}", path);
                return false;
            }
            return true;
        }

        const std::string tempPath = path + ".tmp";
        {
            std::ofstream file(tempPath, std::ios::binary | std::ios::trunc);
            if (!file) {
                BRK_CORE_ERROR("FileSystem: failed to open temp file for writing: {}", tempPath);
                return false;
            }
            if (!content.empty()) {
                file.write(content.data(), static_cast<std::streamsize>(content.size()));
            }
            file.flush();
            if (!file) {
                BRK_CORE_ERROR("FileSystem: failed to write temp file: {}", tempPath);
                return false;
            }
        }

        std::error_code ec;
        fs::rename(tempPath, path, ec);
        if (ec) {
            // Windows 上 rename 不能覆盖已存在文件，退化为先删目标再 rename。
            std::error_code removeEc;
            fs::remove(path, removeEc);
            ec.clear();
            fs::rename(tempPath, path, ec);
        }
        if (ec) {
            BRK_CORE_ERROR("FileSystem: failed to rename {} to {}: {}", tempPath, path, ec.message());
            std::error_code cleanupEc;
            fs::remove(tempPath, cleanupEc);
            return false;
        }
        return true;
    }

    bool FileSystem::MoveFile(const std::string& from, const std::string& to) {
        if (from.empty() || to.empty()) {
            BRK_CORE_ERROR("FileSystem: MoveFile called with empty path");
            return false;
        }
        std::error_code ec;
        if (!fs::exists(from, ec) || ec) {
            BRK_CORE_ERROR("FileSystem: move source does not exist: {}", from);
            return false;
        }
        if (fs::exists(to, ec) && !ec) {
            BRK_CORE_ERROR("FileSystem: move destination already exists: {}", to);
            return false;
        }
        const fs::path destination(to);
        if (!destination.parent_path().empty()) {
            if (!CreateDirectories(destination.parent_path().string())) {
                return false;
            }
        }
        ec.clear();
        fs::rename(from, to, ec);
        if (!ec) {
            return true;
        }
        if (ec != std::errc::cross_device_link) {
            BRK_CORE_ERROR("FileSystem: failed to move {} to {}: {}", from, to, ec.message());
            return false;
        }

        // 跨卷 rename 失败，退化为 copy + remove。
        ec.clear();
        fs::copy_file(from, to, fs::copy_options::none, ec);
        if (ec) {
            BRK_CORE_ERROR("FileSystem: failed to copy {} to {} across devices: {}", from, to, ec.message());
            return false;
        }
        ec.clear();
        fs::remove(from, ec);
        if (ec) {
            BRK_CORE_ERROR("FileSystem: copied {} to {}, but failed to remove source: {}", from, to, ec.message());
            std::error_code rollbackEc;
            fs::remove(to, rollbackEc);
            return false;
        }
        return true;
    }

    bool FileSystem::Delete(const std::string& path) {
        if (path.empty()) {
            return false;
        }
        std::error_code ec;
        fs::remove(path, ec);
        if (ec) {
            BRK_CORE_ERROR("FileSystem: failed to delete {}: {}", path, ec.message());
            return false;
        }
        return true;
    }

    bool FileSystem::CreateDirectories(const std::string& path) {
        if (path.empty()) {
            return true;
        }
        std::error_code ec;
        fs::create_directories(path, ec);
        if (ec) {
            BRK_CORE_ERROR("FileSystem: failed to create directories {}: {}", path, ec.message());
            return false;
        }
        return true;
    }

    // ---- meta ----

    std::string FileSystem::GetMetaPath(const std::string& assetPath) {
        if (assetPath.empty() || IsMetaFile(assetPath)) {
            return assetPath;
        }
        return assetPath + ".meta";
    }

    bool FileSystem::IsMetaFile(const std::string& path) {
        return EndsWith(path, ".meta");
    }

    bool FileSystem::HasMetaFile(const std::string& path) {
        if (path.empty()) {
            return false;
        }
        return Exists(GetMetaPath(path));
    }

    bool FileSystem::IsTempFile(const std::string& path) {
        return EndsWith(path, ".tmp");
    }

    bool FileSystem::ReadMeta(const std::string& assetPath, AssetMeta& outMeta) {
        if (assetPath.empty() || IsMetaFile(assetPath)) {
            BRK_CORE_ERROR("FileSystem: ReadMeta expects an asset path, got: {}", assetPath);
            return false;
        }
        const std::string metaPath = GetMetaPath(assetPath);
        std::string content;
        if (!ReadFile(metaPath, content)) {
            return false;
        }

        bool hasHigh = false;
        bool hasLow = false;
        uint64_t high = 0;
        uint64_t low = 0;
        uint64_t version = 0;
        AssetType type = AssetType::None;

        std::istringstream stream(content);
        std::string line;
        while (std::getline(stream, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == '#') {
                continue;
            }
            const size_t separator = line.find('=');
            if (separator == std::string::npos) {
                BRK_CORE_WARN("FileSystem: ignoring malformed meta line in {}: {}", metaPath, line);
                continue;
            }
            const std::string key = Trim(line.substr(0, separator));
            const std::string value = Trim(line.substr(separator + 1));

            if (key == "uuid_high") {
                if (!ParseUInt64(value, high)) {
                    BRK_CORE_ERROR("FileSystem: invalid uuid_high in {}", metaPath);
                    return false;
                }
                hasHigh = true;
            } else if (key == "uuid_low") {
                if (!ParseUInt64(value, low)) {
                    BRK_CORE_ERROR("FileSystem: invalid uuid_low in {}", metaPath);
                    return false;
                }
                hasLow = true;
            } else if (key == "version") {
                if (!ParseUInt64(value, version)) {
                    BRK_CORE_ERROR("FileSystem: invalid version in {}", metaPath);
                    return false;
                }
            } else if (key == "type") {
                if (!AssetTypeFromString(value, type)) {
                    BRK_CORE_ERROR("FileSystem: invalid type '{}' in {}", value, metaPath);
                    return false;
                }
            }
            // 未知 key 忽略，方便以后加字段
        }

        if (!hasHigh || !hasLow) {
            BRK_CORE_ERROR("FileSystem: meta file is missing uuid fields: {}", metaPath);
            return false;
        }

        UUid id;
        id.high = high;
        id.low = low;
        outMeta = AssetMeta(id, version, type, assetPath);
        return true;
    }

    bool FileSystem::WriteMeta(const std::string& assetPath, const AssetMeta& meta) {
        if (assetPath.empty() || IsMetaFile(assetPath)) {
            BRK_CORE_ERROR("FileSystem: WriteMeta expects an asset path, got: {}", assetPath);
            return false;
        }
        const UUid& id = meta.GetUuid();
        std::ostringstream content;
        content << "uuid_high=" << id.high << "\n"
                << "uuid_low=" << id.low << "\n"
                << "version=" << meta.GetVersion() << "\n"
                << "type=" << AssetTypeToString(meta.GetType()) << "\n";
        return WriteFile(GetMetaPath(assetPath), content.str(), true);
    }

    bool FileSystem::MoveFileWithMeta(const std::string& from, const std::string& to) {
        if (from.empty() || to.empty()) {
            BRK_CORE_ERROR("FileSystem: MoveFileWithMeta called with empty path");
            return false;
        }
        if (IsMetaFile(from) || IsMetaFile(to)) {
            BRK_CORE_ERROR("FileSystem: MoveFileWithMeta expects asset paths, not meta files");
            return false;
        }

        const std::string src = NormalizePath(from);
        const std::string dst = NormalizePath(to);
        if (src == dst) {
            return true;
        }
        if (!Exists(src)) {
            BRK_CORE_ERROR("FileSystem: move source does not exist: {}", src);
            return false;
        }
        if (!IsRegularFile(src)) {
            BRK_CORE_ERROR("FileSystem: MoveFileWithMeta only supports regular files: {}", src);
            return false;
        }
        if (Exists(dst)) {
            BRK_CORE_ERROR("FileSystem: move destination already exists: {}", dst);
            return false;
        }

        const fs::path dstPath(dst);
        if (!dstPath.parent_path().empty() && !CreateDirectories(dstPath.parent_path().string())) {
            return false;
        }

        if (!MoveFile(src, dst)) {
            return false;
        }

        const std::string srcMeta = GetMetaPath(src);
        const std::string dstMeta = GetMetaPath(dst);
        if (Exists(srcMeta)) {
            if (!MoveFile(srcMeta, dstMeta)) {
                BRK_CORE_ERROR("FileSystem: failed to move meta {} -> {}, rolling back asset move", srcMeta, dstMeta);
                if (!MoveFile(dst, src)) {
                    BRK_CORE_ERROR("FileSystem: failed to roll back asset move {} -> {}", dst, src);
                }
                return false;
            }
        }
        return true;
    }

    FileList FileSystem::ListFiles(const std::string& path) {
        return FileList(path, false);
    }

    FileList FileSystem::ListFilesRecursive(const std::string& path) {
        return FileList(path, true);
    }

}
