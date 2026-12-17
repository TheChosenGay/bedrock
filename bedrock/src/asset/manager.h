#pragma once

#include "uuid.h"
#include "asset.h"
#include "bedrock/core.h"
#include <string>
#include <unordered_map>

namespace brk {
    class AssetManager {
    public:
        Ref<AssetHandle> GetAsset(const UUid& id) {
            return m_assets[id];
        }

        void AddAsset(const std::string& filepath) {
            auto& importer = m_importers[GetAssetType(filepath)];
            if (importer) {
                auto asset = importer->Import(filepath);
            }
            // 获取UUid 并 注册

        }
    private:
        static AssetType GetAssetType(const std::string& filepath) {
            return GetAssetTypeFromPath(filepath);
        }

    private:
        static std::unordered_map<AssetType, Scope<AssetImporter>> m_importers;
        std::unordered_map<UUid, Ref<AssetHandle>> m_assets;
    };
}
