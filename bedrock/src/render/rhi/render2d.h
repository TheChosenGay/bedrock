#pragma once
#include <array>
#include <glm/glm.hpp>
#include "asset/asset.h"


namespace brk {
constexpr int ELEMENT_INDEX_NUM = 6;

constexpr int MAX_VERTEX_NUM = 4 * 10000; // 10000 quads
constexpr int MAX_INDEX_NUM = ELEMENT_INDEX_NUM * 10000; // 10000 quads
constexpr int MAX_TEXTURE_SLOTS = 16; 

struct Render2DVertex {
    glm::vec3 position;
    glm::vec2 texCoord;
    float texSlot;

    static constexpr int ElemCount() {
        return 6;
    }
    // float bytes
    static constexpr int ElemBytes() { return 4; }
};



struct RenderTransform {
    glm::vec3 scale;
    glm::vec3 translate;
    float rotation;
};

struct Render2DQuad {
    glm::vec3 leftTop;      // 0
    glm::vec3 leftBottom;    // 1
    glm::vec3 rightBottom;  // 2
    glm::vec3 rightTop;     // 3
    RenderTransform transform;
    AssetHandle texture; // 这里缺少了对纹理对强校验，后续可以补充
    AssetHandle default_texture; // 默认纹理
};

struct CameraData {
    glm::mat4 view;
    glm::mat4 projection;
};

struct Render2DData {
    Render2DData();
    std::array<float, Render2DVertex::ElemCount() * MAX_VERTEX_NUM> vertices;
    std::array<uint32_t, MAX_INDEX_NUM> indices;
    std::array<AssetHandle, MAX_TEXTURE_SLOTS> textures;
    CameraData camera;


    bool AddQuad(Render2DQuad quad);
    std::tuple<bool, int> AddAsset(AssetHandle handle);
    void Clear();

    int m_vertexSize;
    int m_indexSize;
};

class Render2D {
public:
    static void InitContext();
    static void BeginScene(CameraData camera);
    static void DrawQuad(Render2DQuad quad);
    static void Flush();
    static void EndScene();
private:
    static Render2DData *s_render2DData;
    static void InitRender2DData();
};

}
