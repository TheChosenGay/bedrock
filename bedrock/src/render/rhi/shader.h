#pragma once
#include <cstdint>
#include <string>

namespace brk {
    
    enum class ShaderType {
        None = 0,
        OpenGL = 1,
    };

    class Shader {
        public:
            Shader();
            virtual ~Shader();
            
            virtual void Bind() const = 0;
            virtual void Unbind() const = 0;
            
            static Shader* Create(const std::string& vertexShader, const std::string& fragmentShader);
            static ShaderType GetShaderType() { return s_shaderType; }
            static ShaderType s_shaderType;
    };
}