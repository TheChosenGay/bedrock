#include "asset.h"

namespace brk {


    AssetImporter* GetAssetImporter(AssetType type) {
        switch (type) {
            case AssetType::Shader: return nullptr;
            case AssetType::Texture: return nullptr;
            default: return nullptr;
        }
        return nullptr;
    }

}
