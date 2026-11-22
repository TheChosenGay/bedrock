#include "vertex_array.h"
#include "platform/opengl/ogl_vertex_array.h"

namespace brk {
    VertexArray::VertexArray(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer) {
        m_vertexBuffer.reset(vertexBuffer);
        m_indexBuffer.reset(indexBuffer);
    }

    VertexArray::~VertexArray() {
    }
    
    VertexArray* VertexArray::Create(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer) {
        switch (Shader::GetRenderBackendType()) {
            case RenderBackendType::OpenGL: return new OpenGLVertexArray(vertexBuffer, indexBuffer);
            default: return nullptr;
        }
    }

}