#pragma once

#include "buffer.h"
#include "shader.h"

namespace brk {

    class VertexArray {
    public: 
        VertexArray(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer);
        virtual ~VertexArray();
        
        static VertexArray* Create(VertexBuffer* vertexBuffer, IndexBuffer* indexBuffer);

        virtual void Bind() const = 0;
        virtual void Unbind() const = 0;
        const IndexBuffer& GetIndexBuffer() const { return *m_indexBuffer; }
        const VertexBuffer& GetVertexBuffer() const { return *m_vertexBuffer; }

    protected:
        std::shared_ptr<VertexBuffer> m_vertexBuffer;
        std::shared_ptr<IndexBuffer> m_indexBuffer;
        uint32_t m_renderId;
    };
}