#pragma once
#include "asset.h"
#include "../render/rhi/shader.h"

namespace brk {

    class ShaderAsset : public Asset {
    public:
        ShaderAsset(const Ref<Shader>& shader) : m_shader(shader) {}
        const AssetType GetType() const override { return AssetType::Shader; }
        virtual ~ShaderAsset() = default;
        void Bind() const {m_shader->Bind();}
        void Unbind() const {m_shader->Unbind();}
        void UploadInt(const std::string& name, int value) { m_shader->UploadInt(name, value); }
        void UploadMat4(const std::string& name, const glm::mat4& value) { m_shader->UploadMat4(name, value); }
    protected:
        Ref<Shader> m_shader;
    };

    class ShaderAssetImporter : public AssetImporter {
    public:
        Ref<Asset> Import(const std::string& path) override;
        virtual ~ShaderAssetImporter() = default;
    };
}
