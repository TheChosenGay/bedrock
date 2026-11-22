#include "shader.h"
#include "platform/opengl/ogl_shader.h"
#include "log.h"

namespace brk {
    RenderBackendType Shader::s_shaderType = RenderBackendType::OpenGL;

    Shader* Shader::Create(const std::string& vertexShader, const std::string& fragmentShader) {
        switch (Shader::GetRenderBackendType()) {
            case RenderBackendType::OpenGL:
                return new OpenGLShader(vertexShader, fragmentShader);
            case RenderBackendType::None:
                BRK_CORE_ERROR("Shader type not supported");
                return nullptr;
        }
        return nullptr;
    }
    
    Shader::~Shader() {
    }
    
    Shader::Shader() {
        
    }
    
}