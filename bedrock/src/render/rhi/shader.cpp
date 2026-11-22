#include "shader.h"
#include "platform/opengl/ogl_shader.h"
#include "log.h"

namespace brk {

    Shader* Shader::Create(const std::string& vertexShader, const std::string& fragmentShader) {
        switch (GetRenderBackendType()) {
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