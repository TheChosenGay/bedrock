#include "viewport_layer.h"
#include <imgui.h>


ViewportLayer::ViewportLayer(): Layer("ViewportLayer") {

        float vertices[] = {
            // position: 3  color: 4 texCoord: 2
            -0.5f, -0.5f, 0.0f, 0.8f, 0.2f, 0.2f, 1.0f, 0.0f, 0.0f,
             0.5f, -0.5f, 0.0f, 0.2f, 0.8f, 0.2f, 1.0f, 1.0f, 0.0f,
            -0.5f,  0.5f, 0.0f, 0.2f, 0.2f, 0.8f, 1.0f, 0.0f, 1.0f,
             0.5f,  0.5f, 0.0f, 0.2f, 0.3f, 0.3f, 1.0f, 1.0f, 1.0f
        };
        
        uint32_t indices[] = {
            0, 1, 2,
            2, 1, 3 
        };

        brk::VertexLayout* layout = brk::VertexLayout::Create({
            {"aPos", brk::ShaderDataType::Float3},
            {"aColor", brk::ShaderDataType::Float4},
            {"aTexCoord", brk::ShaderDataType::Float2},
        });
        // 绑定顺序: buffer -> layout
        brk::VertexBuffer* vertexBuffer = brk::VertexBuffer::Create(vertices, sizeof(vertices));
        vertexBuffer->SetLayout(layout);

        brk::IndexBuffer* indexBuffer = brk::IndexBuffer::Create(indices, sizeof(indices));
        
        m_vertexArray.reset(brk::VertexArray::Create(vertexBuffer, indexBuffer));

        m_camera = CreateRef<brk::OthroCamera>(glm::vec3(0.0f));
        m_camera->SetViewportSize(1280, 720);
        m_shader.reset(brk::Shader::Create("assets/default.shader"));
        m_texture.reset(brk::Texture2D::Create("assets/Lenna.jpg"));
        m_fbo.reset(brk::FrameBuffer::Create(1280, 720));

        brk::Render2D::InitContext();
        m_lennaAssetHandle = brk::AssetManager::GetInstance()->GetAssetHandle("assets/Lenna.jpg");
}

void ViewportLayer::OnUpdate() {
    // render pipeline
    //brk::Render::BeginScene(m_camera);
    //glm::mat4 scale_mat = glm::scale(glm::mat4(1.0f), glm::vec3(0.2f));
    //brk::Render::Submit(m_vertexArray, m_shader, m_texture, glm::translate(glm::mat4(1.0f), glm::vec3(0.5f, 0.0f, 0.0f)) * scale_mat);
    //brk::Render::EndScene();

    // logic

    // render
    int width = static_cast<int>(m_viewportSize.x);
    int height = static_cast<int>(m_viewportSize.y);
    if (width <= 0 || height <= 0) {
        return;
    }
    if (width != m_fbo->GetWidth() || height != m_fbo->GetHeight()) {
        m_fbo->Resize(width, height);
        m_camera->SetViewportSize(width, height);
    }

    m_fbo->Bind();
    brk::RenderCommand::ClearColor(glm::vec4(0.1f, 0.1f, 0.1f, 1.0f));
    brk::RenderCommand::Clear();
    Render();
    m_fbo->Unbind();
}

void ViewportLayer::OnImGuiRender() {
    ImGui::Begin("Scene");
    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x > 0.0f && avail.y > 0.0f) {
        // 方案 A：本帧尺寸记录给下一帧渲染 FBO 用
        m_viewportSize = {avail.x, avail.y};
        ImGui::Image((ImTextureID)(uint64_t)m_fbo->GetColorAttachmentId(), avail, ImVec2(0, 1), ImVec2(1, 0));
    }
    ImGui::End();
}


void ViewportLayer::Render() {
    brk::CameraData cameraData {
        glm::mat4(1.0f),
        m_camera->GetViewProjection(),
    };

    brk::RenderTransform transform {
        scale: glm::vec3(0.2f),
        translate: glm::vec3(0.5f, 0.0f, 0.0f),
        rotation: 0.0f
    };

    brk::Render2DQuad quad = brk::Render2DQuad{
        leftTop : glm::vec3(-0.5f, 0.5f, 0.0f),
        leftBottom : glm::vec3(-0.5f, -0.5f, 0.0f),
        rightBottom : glm::vec3(0.5f, -0.5f, 0.0f),
        rightTop : glm::vec3(0.5f, 0.5f, 0.0f),
        transform: transform,
        texture: m_lennaAssetHandle,
        default_texture: brk::NullAsset,
    };

    brk::Render2D::BeginScene(cameraData);

    brk::Render2D::DrawQuad(quad);
    brk::Render2D::EndScene();
}


void ViewportLayer::OnEvent(brk::Event& event ) {
    BRK_CLIENT_ERROR("ViewPortLayer OnEvent not implemented yet event type = {}", std::to_string(static_cast<int>(event.GetEventType())));
    if (event.GetEventType() == brk::EventType::KeyboardEvent) {
        auto& keyEvent = static_cast<brk::KeyboardEvent&>(event);
        switch(keyEvent.GetKey()) {
            case brk::KEY::W: m_camera->SetPosition(m_camera->GetPosition() + glm::vec3(0.0f, 0.1f, 0.0f)); break;
            case brk::KEY::S: m_camera->SetPosition(m_camera->GetPosition() - glm::vec3(0.0f, 0.1f, 0.0f)); break;
            case brk::KEY::A: m_camera->SetPosition(m_camera->GetPosition() - glm::vec3(0.1f, 0.0f, 0.0f)); break;
            case brk::KEY::D: m_camera->SetPosition(m_camera->GetPosition() + glm::vec3(0.1f, 0.0f, 0.0f)); break;
            default:
                BRK_CLIENT_WARN("not implement key {}", static_cast<int>(keyEvent.GetKey()));
                break;
        }
    }
}
