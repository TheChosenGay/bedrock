#include <bedrock.h>

class ViewportLayer: public brk::Layer {
    public:
    ViewportLayer();
    virtual ~ViewportLayer() = default;

    virtual void OnAttach() override {}
    virtual void OnDetach() override {}
    virtual void OnUpdate() override;
    virtual void OnImGuiRender() override;
    virtual void OnEvent(brk::Event& event) override;

    void Render();
    private:
        Ref<brk::Shader> m_shader;
        Ref<brk::VertexArray> m_vertexArray;
        Ref<brk::Camera> m_camera;
        Ref<brk::Texture2D> m_texture;
        Ref<brk::FrameBuffer> m_fbo;
        glm::vec2 m_viewportSize{1280.0f, 720.0f};
        brk::AssetHandle m_lennaAssetHandle;
};
