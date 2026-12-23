#include "ogl_render_api.h"
#include <glad/glad.h>

namespace brk {
    void OpenGLRenderAPI::Clear() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void OpenGLRenderAPI::ClearColor(const glm::vec4& color) {
        glClearColor(color.r, color.g, color.b, color.a);
    }

    void OpenGLRenderAPI::DrawIndexed(const VertexArray& vertexArray) {
        vertexArray.Bind();
        glDrawElements(GL_TRIANGLES, static_cast<int>(vertexArray.GetIndexBuffer().GetCount()), GL_UNSIGNED_INT, nullptr);
    }
} 
