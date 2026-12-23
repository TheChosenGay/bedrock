#include "shader_asset.h"


namespace brk {
    
    Ref<Asset> ShaderAssetImporter::Import(const std::string& filepath)  {
        Ref<Shader> rShader(Shader::Create(filepath));
        return CreateRef<ShaderAsset>(rShader);
    }
}
