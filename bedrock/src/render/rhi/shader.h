#pragma once
#include <cstdint>
#include <string>
#include <glm/glm.hpp>
#include "api.h"

namespace brk {
    
    enum class ShaderDataType {
        Float,
        Float2,
        Float3,
        Float4,
        Mat3,
        Mat4,
        Int,
        Int2,
        Int3,
        Int4,
        Bool,
    };
    
    static uint32_t ShaderDataTypeComponentCount(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float: return 1;
            case ShaderDataType::Float2: return 2;
            case ShaderDataType::Float3: return 3;
            case ShaderDataType::Float4: return 4;
            case ShaderDataType::Mat3: return 3;
            case ShaderDataType::Mat4: return 4;
            case ShaderDataType::Int: return 1;
            case ShaderDataType::Int2: return 2;
            case ShaderDataType::Int3: return 3;
            case ShaderDataType::Int4: return 4;
            case ShaderDataType::Bool: return 1;
            default: return 0;
        }
    }

    static uint32_t ShaderDataTypeSize(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float: return sizeof(float);
            case ShaderDataType::Float2: return sizeof(float) * 2;
            case ShaderDataType::Float3: return sizeof(float) * 3;
            case ShaderDataType::Float4: return sizeof(float) * 4;
            case ShaderDataType::Mat3: return sizeof(float) * 3 * 3;
            case ShaderDataType::Mat4: return sizeof(float) * 4 * 4;
            case ShaderDataType::Int: return sizeof(int);
            case ShaderDataType::Int2: return sizeof(int) * 2;
            case ShaderDataType::Int3: return sizeof(int) * 3;
            case ShaderDataType::Int4: return sizeof(int) * 4;
            case ShaderDataType::Bool: return sizeof(bool);
            default: return 0;
        }
    }
    

    class Shader {
        public:
            Shader();
            Shader(const std::string& filepath);
            virtual ~Shader();
            
            virtual void Bind() const = 0;
            virtual void Unbind() const = 0;

            virtual void UploadInt(const std::string& name, int value) = 0;
            virtual void UploadFloat(const std::string& name, float value) = 0;
            virtual void UploadFloat3(const std::string&name,  const glm::vec3& value) = 0;
            virtual void UploadMat4(const std::string&name, const glm::mat4& value) = 0;
            
            static Shader* Create(const std::string& filepath);
            static Shader* Create(const std::string& vertexShader, const std::string& fragmentShader);
        protected:
            std::tuple<std::string, std::string> ReadShaderSource() const;
        protected:
            std::string m_filepath;
    };
}
