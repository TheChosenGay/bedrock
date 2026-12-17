#include "asset.h"
#include "texture_asset.h"

namespace brk {


    static AssetImporter* GetAssetImporter(AssetType type) {
        switch (type) {
            case AssetType::Shader: return nullptr;
            case AssetType::Texture: return nullptr;
        }
        return nullptr;
    }

}
