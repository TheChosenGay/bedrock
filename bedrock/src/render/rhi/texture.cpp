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

}
