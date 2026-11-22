#include "buffer.h"
#include "platform/opengl/ogl_buffer.h"
#include "log.h"


namespace brk {

   VertexBuffer::~VertexBuffer() {
   }
   
   VertexBuffer* VertexBuffer::Create(float* vertices, uint32_t size) {
    switch (Shader::GetRenderBackendType()) {
        case RenderBackendType::OpenGL:
            return new OpenGLVertexBuffer(vertices, size);
        case RenderBackendType::None:
            BRK_CORE_ERROR("VertexBuffer type not supported");
            return nullptr;
    }
   }
   
   IndexBuffer::~IndexBuffer() {
   }
   
   IndexBuffer* IndexBuffer::Create(uint32_t* indices, uint32_t size) {
    switch (Shader::GetRenderBackendType()) {
        case RenderBackendType::OpenGL:
            return new OpenGLIndexBuffer(indices, size);
        case RenderBackendType::None:
            BRK_CORE_ERROR("IndexBuffer type not supported");
            return nullptr;
    }
   }
   
}
    