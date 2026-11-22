#pragma once
#include "render/rhi/vertex_array.h"

namespace brk {
    class OpenGLVertexArray : public VertexArray {
    public:
        OpenGLVertexArray(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer);
        virtual ~OpenGLVertexArray();
        
        virtual void Bind() const override;
        virtual void Unbind() const override;
    };
}