#include "ogl_vertex_array.h"
#include <glad/glad.h>
#include <bedrock/core.h>

namespace brk {
    OpenGLVertexArray::OpenGLVertexArray(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer)
    : VertexArray(vertexBuffer, indexBuffer) {
        glGenVertexArrays(1, &m_renderId);
        glBindVertexArray(m_renderId);
        

        BRK_ASSERT(
            m_vertexBuffer != nullptr 
            && m_indexBuffer != nullptr
            && m_vertexBuffer->GetLayout() != nullptr
            && m_vertexBuffer->GetLayout()->GetElements().size() > 0
            , "VertexBuffer and IndexBuffer cannot be nullptr");
        // 内部自己再绑定一次, 这样VertexArray就可以放在VertexBuffer之后了
        m_vertexBuffer->Bind();
        m_vertexBuffer->GetLayout()->Bind();
        m_indexBuffer->Bind();
    }
    
    OpenGLVertexArray::~OpenGLVertexArray() {
        glDeleteVertexArrays(1, &m_renderId);
    }

    void OpenGLVertexArray::Bind() const {
        glBindVertexArray(m_renderId);
    }

    void OpenGLVertexArray::Unbind() const {
        glBindVertexArray(0);
    }
}