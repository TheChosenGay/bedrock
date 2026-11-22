#include "render/rhi/shader.h"


namespace brk {
    class OpenGLShader : public Shader {
        public:
            OpenGLShader(const std::string& vertexShader, const std::string& fragmentShader);
            ~OpenGLShader();

            virtual void Bind() const override;
            virtual void Unbind() const override;
        protected:
            uint32_t m_renderId;
    };
}