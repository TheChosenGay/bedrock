#pragma once

#include "log.h"
#include "asset.h"
#include "bedrock/core.h"
#include <filesystem>
#include <string>
#include <unordered_map>
#include "file/filesystem.h"

namespace brk {
    // register里存储的文件都是相对路径
    class AssetRegister {
    public:
        void Register(AssetHandle handle, const AssetMeta& meta) {
            // handle 和 path可能存在不同步，后续优化
            m_assetMetas.emplace(handle, meta);
            m_pathToMetas.emplace(meta.GetPath(), meta);
        }

        void Unregister(AssetHandle handle) {
            auto it = m_assetMetas.find(handle);
            if (it != m_assetMetas.end()) {
                m_pathToMetas.erase(it->second.GetPath());
                m_assetMetas.erase(it);
            }
        }

        bool IsRegistered(AssetHandle handle) const {
            return m_assetMetas.find(handle) != m_assetMetas.end();
        }

        const AssetMeta GetMeta(AssetHandle handle) const {
            auto it = m_assetMetas.find(handle);
            if (it == m_assetMetas.end()) {
                return NullMeta;
            }
            return it->second;
        }
        
        const AssetMeta GetMetaByPath(const std::string& path) const {
            if (m_pathToMetas.find(path) == m_pathToMetas.end()) {
                return NullMeta;
            }
            return m_pathToMetas.at(path);
        }

    private:
        std::unordered_map<AssetHandle,AssetMeta>  m_assetMetas;
        std::unordered_map<std::string, AssetMeta> m_pathToMetas;
    };

    class AssetManager {
    public:
        AssetManager(const std::string& rootPath) : m_rootPath(FileSystem::NormalizePath(rootPath)) {
            if (!FileSystem::IsDirectory(m_rootPath)) {
                BRK_CORE_ERROR("Asset root path is not a directory: {}", m_rootPath);
            }
        }

        const std::string& GetRootPath() const { return m_rootPath; }

        // 物理路径（磁盘上的真实路径，可以是相对/绝对）→ 虚拟路径（相对资产根、'/' 分隔）。
        // 不在资产根下时返回空字符串。
        std::string ToVirtualPath(const std::string& physicalPath) const {
            return FileSystem::ToRelativeToRoot(physicalPath, m_rootPath);
        }

        // 虚拟路径 → 物理路径（绝对路径）。
        std::string ToPhysicalPath(const std::string& virtualPath) const {
            return (std::filesystem::path(m_rootPath) / virtualPath).generic_string();
        }

        Ref<Asset> LoadAsset(const AssetHandle handle) {
            if(!m_assetRegister.IsRegistered(handle)) {
                return nullptr;
            }
            auto meta = m_assetRegister.GetMeta(handle);
            if (meta == NullMeta) return nullptr;

            if (meta.GetType() == AssetType::None) {
                return nullptr;
            }
            return LoadAssetFromFilePath(ToPhysicalPath(meta.GetPath()), handle);
        }

        Ref<Asset> LoadAssetFromFilePath(const std::string& filepath, const AssetHandle& handle = NullAsset) {
            auto& importer = m_importers[GetAssetType(filepath)];
            if (importer) {
                auto asset = importer->Import(filepath);
                // 获取UUid 并 注册
                AssetHandle resHandle= (handle == NullAsset) ? AssetHandle::Generate() : handle;
                m_assets[resHandle] = asset;
                return asset;
            }
            BRK_CORE_ERROR("No importer found for asset type: {}", AssetTypeToString(GetAssetType(filepath)));
            return nullptr;
        }

        AssetHandle GetAssetHandle(const std::string& path) {
            auto meta = m_assetRegister.GetMetaByPath(path);
            if (meta == NullMeta) {
                meta = m_assetRegister.GetMetaByPath(ToVirtualPath(path));
            }
            if (meta == NullMeta) return NullAsset;
            return meta.GetUuid();
        }

        Ref<Asset> GetAsset(const std::string& path) {
            auto virtualPath = ToVirtualPath(path);
            auto meta = m_assetRegister.GetMetaByPath(virtualPath);
            if (meta == NullMeta) return nullptr;
            return GetAsset(meta.GetUuid());
        }


        Ref<Asset> GetAsset(AssetHandle handle) {
            if (!m_assetRegister.IsRegistered(handle)) {
                BRK_CORE_ERROR("Asset not registered: {}", handle.ToString());
                return nullptr;
            }
            if (m_assets.find(handle) != m_assets.end()) {
                return m_assets[handle];
            } else {
                return LoadAsset(handle);
            }
        }


        void LoadMeta() {
            for (const auto& file : FileSystem::ListFilesRecursive(m_rootPath)) {
                const AssetType type = GetAssetType(file);
                if (type == AssetType::None) {
                    continue;
                }
                const std::string virtualPath = ToVirtualPath(file);
                if (virtualPath.empty()) {
                    BRK_CORE_WARN("Skipping file outside asset root: {}", file);
                    continue;
                }
                if (FileSystem::HasMetaFile(file)) {
                    AssetMeta meta = NullMeta;
                    if (FileSystem::ReadMeta(file, meta)) {
                        // ReadMeta 填的是物理路径，注册前统一换成相对资产根的虚拟路径。
                        AssetMeta registered(meta.GetUuid(), meta.GetVersion(), meta.GetType(), virtualPath);
                        m_assetRegister.Register(registered.GetUuid(), registered);
                    }
                    continue;
                }
                GenerateMeta(file, virtualPath, type);
            }
        }

        static AssetManager *GetInstance() {
            static AssetManager instance("assets");
            return &instance;
        }

    private:
        static AssetType GetAssetType(const std::string& filepath) {
            return GetAssetTypeFromPath(filepath);
        }


        // physicalPath 用于读写磁盘；virtualPath 存入 registry（相对资产根）。
        void GenerateMeta(const std::string& physicalPath, const std::string& virtualPath, AssetType type) {
            AssetMeta meta(AssetHandle::Generate(), 0, type, virtualPath);
            if (FileSystem::WriteMeta(physicalPath, meta)) {
                m_assetRegister.Register(meta.GetUuid(), meta);
            } else {
                BRK_CORE_ERROR("Failed to write meta file for: {}", physicalPath);
            }
        };

    private:
        static std::unordered_map<AssetType, Scope<AssetImporter>> m_importers;
        std::unordered_map<AssetHandle, Ref<Asset>> m_assets;
        AssetRegister m_assetRegister;
        std::string m_rootPath;
    };
}
