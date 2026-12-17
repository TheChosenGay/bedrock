#include "texture_asset.h"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include "log.h"


namespace brk {


    Texture2DAsset::Texture2DAsset(const Ref<Texture2D>& texture):m_texture(texture) {
    }

    Ref<Asset> Texture2DAssetImporter::Import(const std::string& filepath) {
        stbi_set_flip_vertically_on_load(1);
        int width, height, channels;
        // 第 4 个参数强制展开成 RGBA。JPEG 本身是 3 通道，但内部格式是 GL_RGBA8，
        // macOS 的 OpenGL 会按 4 字节去读，3 通道数据就会串色。
        unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 4);
        if (!data) {
            BRK_CORE_ERROR("Failed to load texture: {0}", filepath);
            return nullptr;
        }
        Ref<Texture2D> texture = Texture2D::Create(data, width, height, channels);
        stbi_image_free(data);

        return CreateRef<Texture2DAsset>(texture);
    }
}
