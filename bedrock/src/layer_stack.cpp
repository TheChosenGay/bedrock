#include "layer_stack.h"
#include "event.h"


namespace brk {
    
    LayerStack::LayerStack() {
    }

    LayerStack::~LayerStack() {
        Clear();
    }

    void LayerStack::Clear() {
        for (auto it = m_layers.rbegin(); it != m_layers.rend(); ++it) {
            (*it)->OnDetach();
            delete *it;
        }
        m_layers.clear();
    }
    
    void LayerStack::OnUpdate() {
        for (auto layer : m_layers) {
            layer->OnUpdate();
        }
    }

    void LayerStack::OnImGuiRender() {
        for (auto layer : m_layers) {
            layer->OnImGuiRender();
        }
    }

    void LayerStack::OnEvent(Event& event) {
        for (auto it = m_layers.rbegin(); it != m_layers.rend(); ++it) {
            (*it)->OnEvent(event);
            if (event.isHandled()) {
                break;
            }
        }
    }

    void LayerStack::PushLayer(Layer* layer) {
        if (layer == nullptr || layer == m_overlayer) {
            return;
        }
        if (m_overlayer) {
            m_layers.insert(m_layers.end() - 1, layer);
        } else {
            m_layers.push_back(layer);
        }
        layer->OnAttach();
    }

    void LayerStack::PopLayer(Layer* layer) {
        if (layer == m_overlayer) {
            return PopOverLayer();
        }

        auto it = std::find(m_layers.begin(), m_layers.end(), layer);
        if (it != m_layers.end()) {
            (*it)->OnDetach();
            delete *it;
            m_layers.erase(it);
        }
    }

    void LayerStack::PushOverLayer(Layer* layer) {
        if (!layer) return;
        if (m_overlayer) {
            m_layers.pop_back();
        }
        m_overlayer = layer;
        m_layers.emplace_back(m_overlayer);
        m_overlayer->OnAttach();
    }

    void LayerStack::PopOverLayer() {
        if (m_overlayer == nullptr) {
            return;
        }
        m_overlayer->OnDetach();
        m_layers.pop_back();
        delete m_overlayer;
        m_overlayer = nullptr;
    }
}
