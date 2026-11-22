#include "../../render/rhi/vertex_layout.h"
#include <glad/glad.h>

namespace brk {
    class OpenGLVertexLayout : public VertexLayout {
    public:
        OpenGLVertexLayout(const std::initializer_list<VertexElement>& elements): VertexLayout(elements) {
            Bind();
        }
        virtual ~OpenGLVertexLayout() = default;

        virtual void Bind() const override;
    };
    
    static  GLenum ShaderDataTypeToOpenGLType(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float: return GL_FLOAT;
            case ShaderDataType::Float2: return GL_FLOAT;
            case ShaderDataType::Float3: return GL_FLOAT;
            case ShaderDataType::Float4: return GL_FLOAT;
            case ShaderDataType::Mat3: return GL_FLOAT;
            case ShaderDataType::Mat4: return GL_FLOAT;
            case ShaderDataType::Int: return GL_INT;
            case ShaderDataType::Int2: return GL_INT;
            case ShaderDataType::Int3: return GL_INT;
            case ShaderDataType::Int4: return GL_INT;
        }
    }
}