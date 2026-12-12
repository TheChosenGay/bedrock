#pragma once
#include "render_api.h"


namespace brk {
    class RenderCommand {
    public:
        static void Clear() {m_renderApi->Clear();}
        static void ClearColor(const glm::vec4& color) {m_renderApi->ClearColor(color);}

        static void DrawIndexed(const VertexArray& vertexArray) {m_renderApi->DrawIndexed(vertexArray);}
    
    private:
        static RenderAPI* m_renderApi;
    };
}
