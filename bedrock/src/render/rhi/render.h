#pragma once
#include "vertex_array.h"
#include "shader.h"
#include "command.h"


namespace brk {
    class Render {
    public:
        static void BeginScene() {}
        static void EndScene() {}
        static void Submit(const VertexArray& vertexArray, const Shader& shader) {
            vertexArray.Bind();
            shader.Bind();
            RenderCommand::DrawIndexed(vertexArray);
        } 
    };
} 