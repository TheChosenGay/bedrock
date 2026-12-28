#pragma once

#include "asset.h"
#include "../render/rhi/texture.h"

namespace brk {

    class Texture2DAsset : public Asset {
    public:
        Texture2DAsset(const Ref<Texture2D> &);
        virtual ~Texture2DAsset() = default;
        virtual const AssetType GetType() const override {
            return AssetType::Texture;
        }

        Ref<Texture2D> GetTexture() const {return m_texture;}
        void Bind(int slot) { m_texture->Bind(slot); }
    protected:
        Ref<Texture2D> m_texture;
    };

    class Texture2DAssetImporter : public AssetImporter {
    public:
        virtual Ref<Asset> Import(const std::string &path) override;
        virtual ~Texture2DAssetImporter() = default;
    };
}
