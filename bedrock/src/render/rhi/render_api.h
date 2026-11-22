#pragma once
#include <glm/glm.hpp>
#include "vertex_array.h"

namespace brk { 

    class RenderAPI {
    public:
        virtual void Clear() = 0;
        virtual void ClearColor(const glm::vec4& color) = 0;
        virtual void DrawIndexed(const VertexArray& vertexArray) = 0;

        static RenderAPI* Create();
    };
}