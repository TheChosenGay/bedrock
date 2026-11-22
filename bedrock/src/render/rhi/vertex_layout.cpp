#include "vertex_layout.h"
#include "shader.h"
#include "platform/opengl/ogl_vertex_layout.h"


namespace brk {
    void VertexLayout::CalculateStrideAndOffset() {
        uint32_t offset = 0;
        m_stride = 0;
        for (auto& element : m_elements) {
            element.Offset = offset;
            offset += element.GetSize();
            m_stride += element.GetSize();
        }
    }
    
    VertexLayout* VertexLayout::Create(const std::initializer_list<VertexElement>& elements) {
        switch (Shader::GetRenderBackendType()) {
            case RenderBackendType::OpenGL:
                return new OpenGLVertexLayout(elements);
            default:
                return nullptr;
        }
    }
}