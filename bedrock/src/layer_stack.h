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
            void Clear();
            void OnUpdate();
            void OnEvent(Event& event);
            
            std::vector<Layer*>::iterator begin() { return m_Layers.begin(); }
            std::vector<Layer*>::const_iterator begin() const { return m_Layers.begin(); }
            std::vector<Layer*>::iterator end() { return m_Layers.end(); }
            std::vector<Layer*>::const_iterator end() const { return m_Layers.end(); }

        private:
            std::vector<Layer*> m_Layers;
    };
}