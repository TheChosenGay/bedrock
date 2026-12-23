#pragma once
#include "asset.h"
#include "../render/rhi/shader.h"

namespace brk {

    class ShaderAsset : public Asset {
    public:
        ShaderAsset(const Ref<Shader>& shader) : m_shader(shader) {}
        const AssetType GetType() const override { return AssetType::Shader; }
        virtual ~ShaderAsset() = default;
    protected:
        Ref<Shader> m_shader;
    };

    class ShaderAssetImporter : public AssetImporter {
    public:
        Ref<Asset> Import(const std::string& path) override;
        virtual ~ShaderAssetImporter() = default;
    };
}
