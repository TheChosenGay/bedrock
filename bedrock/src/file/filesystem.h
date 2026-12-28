#pragma once

#include "asset/asset.h"
#include <filesystem>
#include <string>

namespace brk {


    // 惰性文件范围对象：只保存遍历参数，begin() 时才打开目录流，可以 for 直接遍历。
    // 只产出普通文件，自动跳过 .meta / .tmp；遍历顺序不保证。
    class FileList {
    public:
        class Iterator {
        public:
            // 默认构造得到 end 哨兵。
            Iterator() = default;
            Iterator(const std::string& path, bool recursive);
            const std::string& operator*() const;
            Iterator& operator++();
            bool operator==(const Iterator& other) const;
            bool operator!=(const Iterator& other) const;
        private:
            // 前进一步，失败或到结尾返回 false。
            bool Step();
            // 从当前位置开始前进，直到停在第一个有效文件或 end。
            void AdvanceToValidFile();

            std::filesystem::recursive_directory_iterator m_it;
            std::string m_current;
            bool m_recursive = false;
        };

        Iterator begin() const;
        Iterator end() const;
    private:
        friend class FileSystem;
        FileList(const std::string& path, bool recursive)
            : m_path(path), m_recursive(recursive) {}

        std::string m_path;
        bool m_recursive = false;
    };


    // 通用文件操作 + 资产 meta 文件的命名/读写约定。
    // 不依赖 AssetManager / FileChangeInfo，所有函数都应在主线程调用。
    class FileSystem {
    public:
        // ---- 路径 ----
        // 规范化路径（解析符号链接与 . / ..），失败时退回 lexically_normal。
        static std::string NormalizePath(const std::string& path);
        // 返回 absPath 相对 root 的路径（用 '/' 分隔）。
        // absPath 不在 root 下时返回空字符串。
        static std::string ToRelativeToRoot(const std::string& absPath, const std::string& root);

        // ---- 基础操作 ----
        static bool Exists(const std::string& path);
        static bool IsDirectory(const std::string& path);
        static bool IsRegularFile(const std::string& path);

        // 读取整个文件内容到 out。失败时打错误日志并返回 false。
        static bool ReadFile(const std::string& path, std::string& out);
        // 写整个文件。atomic=true 时先写 path + ".tmp" 再 rename 覆盖目标。
        // 失败时打错误日志并返回 false。
        static bool WriteFile(const std::string& path, const std::string& content, bool atomic = true);
        // 移动文件（可通过的跨卷场景退化为 copy + remove）。目标已存在时失败，不覆盖。
        // 目标父目录不存在会自动创建。
        static bool MoveFile(const std::string& from, const std::string& to);
        // 删除文件，文件本来就不存在视为成功。
        static bool Delete(const std::string& path);
        static bool CreateDirectories(const std::string& path);

        // ---- meta 约定 ----
        // meta 文件是与资产并排的 sidecar：foo.png -> foo.png.meta
        static std::string GetMetaPath(const std::string& assetPath);
        static bool IsMetaFile(const std::string& path);
        static bool HasMetaFile (const std::string& path);
        static bool IsTempFile(const std::string& path);

        // meta 文本格式为 key=value：
        //   uuid_high=<uint64>
        //   uuid_low=<uint64>
        //   version=<uint64>
        //   type=None|Shader|Texture
        // assetPath 传资产文件路径（不是 .meta 路径）。
        static bool ReadMeta(const std::string& assetPath, AssetMeta& outMeta);
        static bool WriteMeta(const std::string& assetPath, const AssetMeta& meta);

        // 移动资产文件，并把它的 meta（如果存在）一起移动到新路径。
        // 不涉及 AssetManager 的路径索引更新；meta 移动失败时会回滚文件移动。
        // 只支持普通文件，不支持目录或 .meta 文件本身。
        static bool MoveFileWithMeta(const std::string& from, const std::string& to);

        // 获取当前目录的文件
        static FileList ListFiles(const std::string& path);
        // 获取当前目录下的文件（递归）
        static FileList ListFilesRecursive(const std::string& path);
    };

}
