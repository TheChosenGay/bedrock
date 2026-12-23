#pragma once
#include "render/rhi/render_api.h"

namespace brk {
    class OpenGLRenderAPI : public RenderAPI {
    public:
        virtual void Clear() override;
        virtual void ClearColor(const glm::vec4& color) override;
        virtual void DrawIndexed(const VertexArray& vertexArray) override;
    };
}
