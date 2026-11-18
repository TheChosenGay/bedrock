#include "layer_stack.h"
#include "event.h"


namespace brk {
    
    LayerStack::LayerStack() {
    }

    LayerStack::~LayerStack() {
        Clear();
    }

    void LayerStack::Clear() {
        for (auto it = m_Layers.rbegin(); it != m_Layers.rend(); ++it) {
            (*it)->OnDetach();
            delete *it;
        }
        m_Layers.clear();
    }
    
    void LayerStack::OnUpdate() {
        for (auto layer : m_Layers) {
            layer->OnUpdate();
        }
    }

    void LayerStack::OnEvent(Event& event) {
        for (auto it = m_Layers.rbegin(); it != m_Layers.rend(); ++it) {
            (*it)->OnEvent(event);
            if (event.isHandled()) {
                break;
            }
        }
    }

    void LayerStack::PushLayer(Layer* layer) {
        m_Layers.push_back(layer);
        layer->OnAttach();
    }

    void LayerStack::PopLayer(Layer* layer) {
        auto it = std::find(m_Layers.begin(), m_Layers.end(), layer);
        if (it != m_Layers.end()) {
            (*it)->OnDetach();
            delete *it;
            m_Layers.erase(it);
        }
    }
}