#include "ogl_shader.h"
#include <glad/glad.h>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

#include "log.h"


namespace brk {
    OpenGLShader::OpenGLShader(const std::string& filepath) : Shader(filepath) {
        auto [vertexShader, fragmentShader] = ReadShaderSource();
        Init(vertexShader, fragmentShader);
    }
    OpenGLShader::OpenGLShader(const std::string& vertexShader, const std::string& fragmentShader) {
        Init(vertexShader, fragmentShader);
    }
    void OpenGLShader::Init(const std::string& vertexShader, const std::string& fragmentShader) {
        if (vertexShader.empty() || fragmentShader.empty()) {
            return;
        }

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
            std::vector<char> message(static_cast<size_t>(length) + 1, '\0');
            glGetShaderInfoLog(vertexShaderId, length, &length, message.data());
            BRK_CORE_ERROR("Failed to compile vertex shader: {}", message.data());
            glDeleteShader(vertexShaderId);
            glDeleteShader(fragmentShaderId);
            return;
        }
        glCompileShader(fragmentShaderId);
        
        result = 0;
        glGetShaderiv(fragmentShaderId, GL_COMPILE_STATUS, &result);
        if (result == GL_FALSE) {
            int32_t length = 0;
            glGetShaderiv(fragmentShaderId, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> message(static_cast<size_t>(length) + 1, '\0');
            glGetShaderInfoLog(fragmentShaderId, length, &length, message.data());
            BRK_CORE_ERROR("Failed to compile fragment shader: {}", message.data());
            glDeleteShader(vertexShaderId);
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
            std::vector<char> message(static_cast<size_t>(length) + 1, '\0');
            glGetProgramInfoLog(m_renderId, length, &length, message.data());
            BRK_CORE_ERROR("Failed to link program: {}", message.data());
            glDeleteProgram(m_renderId);
            m_renderId = 0;
            return;
        }

        glDeleteShader(vertexShaderId);
        glDeleteShader(fragmentShaderId);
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

    void OpenGLShader::UploadInt(const std::string& name, int value) {
        int location = GetLocation(name);
        if (location == -1) {
            return;
        }
        glUniform1i(location, value);
    }

    void OpenGLShader::UploadFloat(const std::string& name, float value) {
        int location = GetLocation(name);
        if (location == -1) {
            return;
        }
        glUniform1f(location, value);
    } 
    void OpenGLShader::UploadFloat3(const std::string&name,  const glm::vec3& value) {
        int location = GetLocation(name);
        if (location == -1) {
            return;
        }
        glUniform3f(location, value.x, value.y, value.z);
    } 
    void OpenGLShader::UploadMat4(const std::string&name, const glm::mat4& value) {
        int location = GetLocation(name);
        if (location == -1) {
            return;
        }
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));

    } 

    int OpenGLShader::GetLocation(const std::string& name) {
        return glGetUniformLocation(m_renderId, name.c_str());
    }

}
