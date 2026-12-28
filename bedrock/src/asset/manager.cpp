#include "manager.h"
#include "texture_asset.h"
#include "shader_asset.h"

namespace brk {

    std::unordered_map<AssetType, Scope<AssetImporter>> AssetManager::m_importers = [] {
        std::unordered_map<AssetType, Scope<AssetImporter>> importers;
        importers.emplace(AssetType::Texture, CreateScope<Texture2DAssetImporter>());
        importers.emplace(AssetType::Shader, CreateScope<ShaderAssetImporter>());
        return importers;
    }();
}
