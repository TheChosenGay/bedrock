#pragma once
#include "vertex_array.h"
#include "shader.h"
#include "command.h"


namespace brk {
    class Render {
    public:
        static void BeginScene() {}
        static void EndScene() {}
        static void Submit(const Ref<VertexArray> vertexArray, const Ref<Shader> shader, const glm::mat4& transform = glm::mat4(1.0f)) {
            vertexArray->Bind();
            shader->Bind();
            shader->UploadMat4("u_Model", transform);
            RenderCommand::DrawIndexed(*vertexArray);
        } 
    };
} 
