#include "dispatch.h"


namespace brk {
    
    void EventDispatcher::Dispatch(const Event& event) {
        for (auto& observer : observers[std::type_index(typeid(event))]) {
            observer(event);
        }
    }

    EventDispatcher * g_eventDispatcher = new EventDispatcher();
}