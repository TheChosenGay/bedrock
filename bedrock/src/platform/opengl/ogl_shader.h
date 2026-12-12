#pragma once
#include "render/rhi/shader.h"
#include <tuple>


namespace brk {
    class OpenGLShader : public Shader {
        public:
            OpenGLShader(const std::string& vertexShader, const std::string& fragmentShader);
            OpenGLShader(const std::string& filepath);
            ~OpenGLShader() override;

            virtual void Bind() const override;
            virtual void Unbind() const override;

            
            virtual void UploadInt(const std::string& name, int value) override;
            virtual void UploadFloat(const std::string& name, float value) override;
            virtual void UploadFloat3(const std::string&name,  const glm::vec3& value) override;
            virtual void UploadMat4(const std::string&name, const glm::mat4& value) override;
        private:
            void Init(const std::string& vertexShader,const std::string& fragmentShader);
            int GetLocation(const std::string& name);

        protected:
            uint32_t m_renderId = 0;
    };
}
