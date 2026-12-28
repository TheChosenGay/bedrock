#include "render2d.h"
#include "asset/asset.h"
#include "asset/shader_asset.h"
#include "log.h"
#include "render/rhi/vertex_array.h"
#include "render/rhi/command.h"
#include "asset/manager.h"
#include "asset/texture_asset.h"
#include <glm/gtc/matrix_transform.hpp>


namespace brk {

// ============================================================ Render2DData====================================================================
Render2DData::Render2DData() {
    Clear();
    for(int i = 0; i < MAX_INDEX_NUM; ++i) {
        uint32_t base = (i / ELEMENT_INDEX_NUM) * 4;
        switch(i%6) {
            case 0: indices[i] = base + 0; break;
            case 1: indices[i] = base + 1; break;
            case 2: indices[i] = base + 3; break;
            case 3: indices[i] = base + 1; break;
            case 4: indices[i] = base + 2; break;
            case 5: indices[i] = base + 3; break;
        }
    }

    vertices.fill(0);

}
bool Render2DData::AddQuad(Render2DQuad quad) {
    //  缓存满了， 纹理满了 
    auto [success, idx] = AddAsset(quad.texture);
    if (m_vertexSize >= vertices.size() 
            || m_indexSize >= indices.size() - ELEMENT_INDEX_NUM
            || !success) {
        return false;
    }

    glm::mat4 scale       = glm::scale(glm::mat4(1.0f), quad.transform.scale);
    glm::mat4 rotation    = glm::rotate(glm::mat4(1.0f), quad.transform.rotation, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 translate   = glm::translate(glm::mat4(1.0f), quad.transform.translate);
    glm::mat4 model       = translate * rotation * scale;
    glm::vec3 leftTop     = model * glm::vec4(quad.leftTop, 1.0);  
    glm::vec3 leftBottom  = model * glm::vec4(quad.leftBottom, 1.0);  
    glm::vec3 rightBottom = model * glm::vec4(quad.rightBottom, 1.0);  
    glm::vec3 rightTop    = model * glm::vec4(quad.rightTop, 1.0);  

    // 0 
    vertices[m_vertexSize++] = leftTop.x;
    vertices[m_vertexSize++] = leftTop.y;
    vertices[m_vertexSize++] = leftTop.z;
    vertices[m_vertexSize++] = 0.0f;
    vertices[m_vertexSize++] = 1.0f;
    vertices[m_vertexSize++] = idx;
    // 1
    vertices[m_vertexSize++] = leftBottom.x;
    vertices[m_vertexSize++] = leftBottom.y;
    vertices[m_vertexSize++] = leftBottom.z;
    vertices[m_vertexSize++] = 0.0f;
    vertices[m_vertexSize++] = 0.0f;
    vertices[m_vertexSize++] = idx;
    // 2
    vertices[m_vertexSize++] = rightBottom.x;
    vertices[m_vertexSize++] = rightBottom.y;
    vertices[m_vertexSize++] = rightBottom.z;
    vertices[m_vertexSize++] = 1.0f;
    vertices[m_vertexSize++] = 0.0f;
    vertices[m_vertexSize++] = idx;
    // 3
    vertices[m_vertexSize++] = rightTop.x;
    vertices[m_vertexSize++] = rightTop.y;
    vertices[m_vertexSize++] = rightTop.z;
    vertices[m_vertexSize++] = 1.0f;
    vertices[m_vertexSize++] = 1.0f;
    vertices[m_vertexSize++] = idx;

    m_indexSize += ELEMENT_INDEX_NUM;
    return true;
}

// 添加Asset失败
std::tuple<bool, int> Render2DData::AddAsset(AssetHandle handle) {
    for (int i = 0; i < MAX_TEXTURE_SLOTS; ++i) {
        if (textures[i] == NullAsset) {
            textures[i] = handle;
            return {true, i};
        } else {
            if (textures[i] == handle) {
                return {true, i};
            }
        }
    }
    return {false, -1};

}


void Render2DData::Clear() {
    m_vertexSize = 0;
    m_indexSize = 0;
    textures.fill(NullAsset);
}



// ============================================================ Render2D ====================================================================
void Render2D::InitRender2DData() {
    s_render2DData = new Render2DData();

}


Render2DData* Render2D::s_render2DData = new Render2DData();

void Render2D::InitContext() {
    Render2D::InitRender2DData();
}

void Render2D::BeginScene(CameraData camera) {
    s_render2DData->camera = camera;
}

void Render2D::DrawQuad(Render2DQuad quad) {
    if(!s_render2DData->AddQuad(quad)) {
        // 满了
        Flush();
        s_render2DData->AddQuad(quad);
    }
}

void Render2D::Flush() {
    VertexBuffer *vertexBuffer = VertexBuffer::Create(s_render2DData->vertices.data(), s_render2DData->m_vertexSize * Render2DVertex::ElemBytes());
    VertexLayout *vertexLayout = VertexLayout::Create({
        {"a_Position", ShaderDataType::Float3},
        {"a_TexCoord", ShaderDataType::Float2},
        {"a_TexSlot", ShaderDataType::Float},
    });
    vertexBuffer->SetLayout(vertexLayout);
    IndexBuffer *indexBuffer = IndexBuffer::Create(s_render2DData->indices.data(),  s_render2DData->m_indexSize * sizeof(uint32_t));


    VertexArray* va = VertexArray::Create(vertexBuffer, indexBuffer);
    va->Bind();

    // 这里按道理也应该用AssetManager
    Ref<ShaderAsset> shader = std::static_pointer_cast<ShaderAsset>(AssetManager::GetInstance()->GetAsset("assets/quad.shader"));
    if (!shader) {
        BRK_CORE_ERROR("Failed to load quad shader");
    }
    shader->Bind();

    for (int i = 0; i < MAX_TEXTURE_SLOTS; ++i) {
        if (s_render2DData->textures[i] != NullAsset) {
            shader->UploadInt("u_Textures[" + std::to_string(i) + "]", i);
            Ref<Asset> asset = AssetManager::GetInstance()->GetAsset(s_render2DData->textures[i]);
            if (asset && asset->GetType() == AssetType::Texture) {
                auto texture = std::static_pointer_cast<Texture2DAsset>(asset);
                texture->GetTexture()->Bind(i);
            } else {
                BRK_CORE_ERROR("Texture asset expected for slot {}", i);
            }
        }
    }

    shader->UploadMat4("u_ViewProjection", s_render2DData->camera.projection * s_render2DData->camera.view);
    RenderCommand::DrawIndexed(*va);

    // 清理上一批次数据
    s_render2DData->Clear();
}

void Render2D::EndScene() {
    Flush();
}

}
