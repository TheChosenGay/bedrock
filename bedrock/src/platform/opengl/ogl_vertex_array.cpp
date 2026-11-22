#include "ogl_vertex_array.h"
#include <glad/glad.h>

namespace brk {
    OpenGLVertexArray::OpenGLVertexArray(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer)
    : VertexArray(vertexBuffer, indexBuffer) {
        glGenVertexArrays(1, &m_renderId);
        glBindVertexArray(m_renderId);
        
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