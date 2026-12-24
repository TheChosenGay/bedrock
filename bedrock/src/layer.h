#pragma once

#include <string>
#include "event.h"

namespace brk {
    class Layer {
    protected:
        std::string m_DebugName;
    public:
        Layer(const std::string& name = "Layer");
        virtual ~Layer();
        
        virtual void OnAttach() = 0;
        virtual void OnDetach() = 0;
        virtual void OnUpdate() = 0;
        virtual void OnImGuiRender() {}
        virtual void OnEvent(Event& event) = 0;
    };
}
    
