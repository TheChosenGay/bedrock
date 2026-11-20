#include "shader.h"
#include "platform/opengl/opengl_shader.h"
#include "log.h"

namespace brk {
    ShaderType Shader::s_shaderType = ShaderType::OpenGL;

    Shader* Shader::Create(const std::string& vertexShader, const std::string& fragmentShader) {
        switch (Shader::GetShaderType()) {
            case ShaderType::OpenGL:
                return new OpenGLShader(vertexShader, fragmentShader);
            case ShaderType::None:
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