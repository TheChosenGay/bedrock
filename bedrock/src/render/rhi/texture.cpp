#include "texture.h"
#include "api.h"
#include "../../platform/opengl/ogl_texture2d.h"

namespace brk {
   Texture2D* Texture2D::Create(const std::string& filepath) {
       switch (GetRenderBackendType()) {
           case RenderBackendType::OpenGL:
               return new OpenGLTexture2D(filepath);
           default:
               return nullptr;
       }
   }

    Ref<Texture2D> Texture2D::Create(const unsigned char *data, int width, int height, int channels) {
        switch (GetRenderBackendType()) {
            case RenderBackendType::OpenGL:
                return CreateRef<OpenGLTexture2D>(data, width, height, channels);
            default:
                return nullptr;
        }

    }

}
