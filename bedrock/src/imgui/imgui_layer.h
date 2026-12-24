#pragma once

#include <memory>
#include "layer.h"

namespace brk {

class ImGuiLayer : public Layer {
public:
    explicit ImGuiLayer(const std::string& name, std::shared_ptr<void> nativeWindow);
    ~ImGuiLayer();

    virtual void OnAttach() override;
    virtual void OnDetach() override;
    virtual void OnUpdate() override;
    virtual void OnImGuiRender() override;
    void Begin();
    void End();
    virtual void OnEvent(Event& event) override;
protected:
    std::weak_ptr<void> m_NativeWindow;
};

}
