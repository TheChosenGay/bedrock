#include "ogl_vertex_layout.h"
#include <glad/glad.h>


namespace brk {
    void OpenGLVertexLayout::Bind() const {
        for (auto idx = 0; idx < m_elements.size(); idx++) {
            const auto& element = m_elements[idx];
            glEnableVertexAttribArray(idx);
            glVertexAttribPointer(
                idx, 
                element.GetComponentCount(), 
                ShaderDataTypeToOpenGLType(element.Type), 
                element.Normalized, 
                GetStride(), 
                (void*)element.Offset);
        }
    }
}