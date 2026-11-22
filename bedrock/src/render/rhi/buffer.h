#pragma once

#include <cstdint>
#include <bedrock/core.h>
#include "shader.h"
#include "vertex_layout.h"
#include <memory>


namespace brk {
    class VertexBuffer {
    public:
        virtual ~VertexBuffer();
        virtual void Bind() const = 0;
        virtual void Unbind() const = 0;

        void SetLayout(VertexLayout* layout) {
            BRK_ASSERT(layout != nullptr && layout->GetElements().size() > 0 , 
                "Layout cannot be nullptr and must have at least one element");
            m_layout.reset(layout);
            m_layout->Bind();
        }
        const std::shared_ptr<VertexLayout>& GetLayout() const {
            return m_layout;
        }

        static VertexBuffer* Create(float* vertices, uint32_t size);
    protected:
        uint32_t m_rendererID;
        std::shared_ptr<VertexLayout> m_layout;
    };
    


    class IndexBuffer {
    public:
        virtual ~IndexBuffer();

        virtual void Bind() const = 0;
        virtual void Unbind() const = 0;
        uint32_t GetCount() const { return m_count; }
        static IndexBuffer* Create(uint32_t* indices, uint32_t size);
    protected:
        explicit IndexBuffer(uint32_t size) : m_count(size / static_cast<uint32_t>(sizeof(uint32_t))) {}
        uint32_t m_rendererID;
        uint32_t m_count;
    };
}
