#pragma once

#include "layer.h"
#include "event.h"
#include <vector>

namespace brk {
    class LayerStack {
        public:
            LayerStack();
            ~LayerStack();
            
            void PushLayer(Layer* layer);
            void PopLayer(Layer* layer);
            void PushOverLayer(Layer* layer);
            void PopOverLayer();
            void Clear();
            void OnUpdate();
            void OnImGuiRender();
            void OnEvent(Event& event);
            
            std::vector<Layer*>::iterator begin() { return m_layers.begin(); }
            std::vector<Layer*>::const_iterator begin() const { return m_layers.begin(); }
            std::vector<Layer*>::iterator end() { return m_layers.end(); }
            std::vector<Layer*>::const_iterator end() const { return m_layers.end(); }

        private:
            std::vector<Layer*> m_layers;
            Layer * m_overlayer;
    };
}
