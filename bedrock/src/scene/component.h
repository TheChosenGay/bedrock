#pragma once
#include "../asset/uuid.h"
#include <string>
#include "../asset/asset.h"

namespace brk {

    struct IDComponent {
        IDComponent(const UUid&id) : m_id(id) {}
        UUid m_id;
    };

    struct TagComponent {
        TagComponent(const std::string& tag) : m_tag(tag) {}
        std::string m_tag;
    };

    struct TransformComponent {
        float m_position[3] = { 0.0f, 0.0f, 0.0f };
        float m_rotation[3] = { 0.0f, 0.0f, 0.0f };
        float m_scale[3] = { 1.0f, 1.0f, 1.0f };
    };

    struct SpriteRenderComponent {
        Ref<AssetHandle> texture;
        // Materials
    };
}
