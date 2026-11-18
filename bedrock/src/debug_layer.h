#pragma once

#include "layer.h"


namespace brk {
    class DebugLayer : public Layer {
    public:
        DebugLayer();
        ~DebugLayer();

        void OnAttach() override;
        void OnDetach() override;
        void OnUpdate() override;
        void OnEvent(Event& event) override;
    };
}

