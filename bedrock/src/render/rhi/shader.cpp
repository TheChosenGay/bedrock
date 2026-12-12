#include "shader.h"
#include "platform/opengl/ogl_shader.h"
#include "log.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace brk {

    Shader::Shader(const std::string& filepath): m_filepath(filepath){

    }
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

    Shader* Shader::Create(const std::string& filepath) {
        switch (GetRenderBackendType()) {
            case RenderBackendType::OpenGL:
                return new OpenGLShader(filepath);
            case RenderBackendType::None:
                BRK_CORE_ERROR("Shader type not supported");
                return nullptr;
        }
        return nullptr;
    }

    std::tuple<std::string, std::string> Shader::ReadShaderSource() const {
        std::ifstream file(m_filepath, std::ios::in | std::ios::binary);
        if (!file.is_open()) {
            BRK_CORE_ERROR("Failed to open shader file: {}", m_filepath);
            return {};
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        const std::string source = buffer.str();

        const std::string vertexToken = "#type vertex";
        const std::string fragmentToken = "#type fragment";

        const size_t vertexPos = source.find(vertexToken);
        const size_t fragmentPos = source.find(fragmentToken);
        if (vertexPos == std::string::npos || fragmentPos == std::string::npos) {
            BRK_CORE_ERROR("Shader file '{}' must contain '{}' and '{}' sections",
                           m_filepath, vertexToken, fragmentToken);
            return {};
        }

        auto section = [&source](size_t tokenPos, const std::string& token, size_t endPos) {
            const size_t begin = tokenPos + token.size();
            return begin < endPos ? source.substr(begin, endPos - begin) : std::string();
        };

        std::string vertexSource;
        std::string fragmentSource;
        if (vertexPos < fragmentPos) {
            vertexSource = section(vertexPos, vertexToken, fragmentPos);
            fragmentSource = source.substr(fragmentPos + fragmentToken.size());
        } else {
            fragmentSource = section(fragmentPos, fragmentToken, vertexPos);
            vertexSource = source.substr(vertexPos + vertexToken.size());
        }

        return { vertexSource, fragmentSource };
    }
    
    Shader::~Shader() {
    }
    
    Shader::Shader() {
        
    }
    
}
