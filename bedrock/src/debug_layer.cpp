#include "debug_layer.h"
#include "log.h"
#include <string>


namespace brk {
    DebugLayer::DebugLayer() : Layer("DebugLayer") {}
    DebugLayer::~DebugLayer() {}

    void DebugLayer::OnAttach() {}
    void DebugLayer::OnDetach() {}
    void DebugLayer::OnEvent(Event& event) {
        BRK_CORE_TRACE(std::to_string(static_cast<int>(event.GetEventType())));
    }
    void DebugLayer::OnUpdate() {}
}