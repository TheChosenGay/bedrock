#pragma once
#include "shader.h"
#include <vector>
#include <string>

namespace brk  {
    struct VertexElement {
        std::string Name;
        ShaderDataType Type;
        uint32_t Offset;
        bool Normalized;

        VertexElement(const std::string& name, ShaderDataType type, bool normalized = false)
            : Name(name), Type(type), Offset(0), Normalized(normalized) {}
        inline uint32_t GetSize() const { return ShaderDataTypeSize(Type); }
        inline uint32_t GetComponentCount() const { return ShaderDataTypeComponentCount(Type); }
        virtual ~VertexElement() = default;
    };
    
    /**+
     * VertexLayout vt = VertexLayout({
     *  { "Position", ShaderDataType::Float3 },
     *  { "Color", ShaderDataType::Float4 },
     * });
     * 
     */

    class VertexLayout {
    public:
        VertexLayout(const std::initializer_list<VertexElement>& elements): m_elements(elements) {
            CalculateStrideAndOffset();
        }
        virtual ~VertexLayout() = default;

        inline uint32_t GetStride() const { return m_stride; }
        const std::vector<VertexElement>& GetElements() const { return m_elements; }

        virtual void Bind() const = 0;
        
        std::vector<VertexElement>::const_iterator begin() const { return m_elements.begin(); }
        std::vector<VertexElement>::const_iterator end() const { return m_elements.end(); }
        
        static VertexLayout* Create(const std::initializer_list<VertexElement>& elements);
        
    private:
        void CalculateStrideAndOffset();
    protected:
        std::vector<VertexElement> m_elements;
        uint32_t m_stride;
    };
}
    