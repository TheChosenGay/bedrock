#pragma once

#include "log.h"
#include "asset.h"
#include "bedrock/core.h"
#include <string>
#include <unordered_map>

namespace brk {
    class AssetManager {
    public:
        AssetHandle AddAsset(const std::string& filepath) {
            auto& importer = m_importers[GetAssetType(filepath)];
            if (importer) {
                auto asset = importer->Import(filepath);
                // 获取UUid 并 注册
                AssetHandle handle= AssetHandle::Generate();
                m_assets[handle] = asset;
                return handle;
            }
            BRK_CORE_ERROR("Failed to import asset: {}", filepath); 
            return NullAsset;
        }

        Ref<Asset> GetAsset(AssetHandle handle) {
            return (m_assets.find(handle) == m_assets.end()) ? nullptr : m_assets[handle];
        }

        static AssetManager *GetInstance() {
            static AssetManager instance;
            return &instance;
        }
    private:
        static AssetType GetAssetType(const std::string& filepath) {
            return GetAssetTypeFromPath(filepath);
        }

    private:
        static std::unordered_map<AssetType, Scope<AssetImporter>> m_importers;
        std::unordered_map<AssetHandle, Ref<Asset>> m_assets;
    };
}
