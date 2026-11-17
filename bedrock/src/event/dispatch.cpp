#include "dispatch.h"
#include "../log.h"


namespace brk {
    
    void EventDispatcher::RegisterObserver(EventType eventType, Observer observer) {
        if (observers.find(eventType) == observers.end()) {
            observers[eventType] = std::vector<Observer>();
        }
        for (auto& o : observers[eventType]) {
            if (o.target_type() == observer.target_type()) {
                BRK_CORE_WARN("Observer already registered");
                return;
            }
        }
        observers[eventType].push_back(observer);
    }

    void EventDispatcher::Dispatch(Event& event) {
        for (auto& observer : observers[event.GetEventType()]) {
            observer(event);
        }
    }

    void EventDispatcher::Dispatch(Event&& event) {
        Dispatch(event);
    }
    
    EventDispatcher * g_eventDispatcher = new EventDispatcher();
}