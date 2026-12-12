#pragma once
#include "vertex_array.h"
#include "shader.h"
#include "command.h"
#include "camera.h"


namespace brk {
    class Render {
    public:
        inline static Ref<Camera> s_camera;
        static void BeginScene(const Ref<Camera> camera) {
            s_camera = camera;
        }
        static void EndScene() {}
        static void Submit(const Ref<VertexArray> vertexArray, const Ref<Shader> shader, const glm::mat4& transform = glm::mat4(1.0f)) {
            vertexArray->Bind();
            shader->Bind();
            shader->UploadMat4("u_Model", transform);
            shader->UploadMat4("u_ViewProjection", s_camera->GetViewProjection());
            RenderCommand::DrawIndexed(*vertexArray);
        } 
    };
} 
