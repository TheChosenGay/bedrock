#pragma once
#include <map>
#include <vector>
#include <functional>
#include "event.h"


namespace brk {

// 观察者模式
using Observer = std::function<void(Event&)>;
class EventDispatcher {
    private:
    std::map<EventType, std::vector<Observer>> observers;
    public:
    void RegisterObserver(EventType eventType, Observer observer);
    void Dispatch(Event& event);
    void Dispatch(Event&& event);
};
extern EventDispatcher * g_eventDispatcher;

#define BRK_REGISTER_OBSERVER(eventType, observer) g_eventDispatcher->RegisterObserver(eventType, observer)
#define BRK_DISPATCH(event) g_eventDispatcher->Dispatch(event)
}