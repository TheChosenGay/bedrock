#include "opengl_shader.h"
#include <glad/glad.h>
#include <format>
#include "log.h"

namespace brk {
    OpenGLShader::OpenGLShader(const std::string& vertexShader, const std::string& fragmentShader) {
        const char* vertexShaderSrc = vertexShader.c_str();
        const char* fragmentShaderSrc = fragmentShader.c_str();
        
        uint32_t vertexShaderId = glCreateShader(GL_VERTEX_SHADER);
        uint32_t fragmentShaderId = glCreateShader(GL_FRAGMENT_SHADER);
        
        glShaderSource(vertexShaderId, 1, &vertexShaderSrc, nullptr);
        glShaderSource(fragmentShaderId, 1, &fragmentShaderSrc, nullptr);
        
        glCompileShader(vertexShaderId);

        int32_t result = 0;
        glGetShaderiv(vertexShaderId, GL_COMPILE_STATUS, &result);
        if (result == GL_FALSE) {
            int32_t length = 0;
            glGetShaderiv(vertexShaderId, GL_INFO_LOG_LENGTH, &length);
            char* message = (char*)alloca(length * sizeof(char));
            glGetShaderInfoLog(vertexShaderId, length, &length, message);
            BRK_CORE_ERROR(fmt::format("Failed to compile vertex shader: {0}", message));
            glDeleteShader(vertexShaderId);
            return;
        }
        glCompileShader(fragmentShaderId);
        
        result = 0;
        glGetShaderiv(fragmentShaderId, GL_COMPILE_STATUS, &result);
        if (result == GL_FALSE) {
            int32_t length = 0;
            glGetShaderiv(fragmentShaderId, GL_INFO_LOG_LENGTH, &length);
            char* message = (char*)alloca(length * sizeof(char));
            glGetShaderInfoLog(fragmentShaderId, length, &length, message);
            BRK_CORE_ERROR(fmt::format("Failed to compile fragment shader: {0}", message));
            glDeleteShader(fragmentShaderId);
            return;
        }

        m_renderId = glCreateProgram();
        glAttachShader(m_renderId, vertexShaderId);
        glAttachShader(m_renderId, fragmentShaderId);
        glLinkProgram(m_renderId);
        glValidateProgram(m_renderId);
        
        result = 0;
        glGetProgramiv(m_renderId, GL_LINK_STATUS, &result);
        if (result == GL_FALSE) {
            int32_t length = 0;
            glGetProgramiv(m_renderId, GL_INFO_LOG_LENGTH, &length);
            char* message = (char*)alloca(length * sizeof(char));
            glGetProgramInfoLog(m_renderId, length, &length, message);
            BRK_CORE_ERROR(fmt::format("Failed to link program: {0}", message));
            glDeleteProgram(m_renderId);
            return;
        }

    }

    OpenGLShader::~OpenGLShader() {
        glDeleteProgram(m_renderId);
    }

    void OpenGLShader::Bind() const {
        glUseProgram(m_renderId);
    }
    
    void OpenGLShader::Unbind() const {
        glUseProgram(0);
    }
}