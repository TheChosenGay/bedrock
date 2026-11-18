#pragma once
#include <map>
#include <vector>
#include <functional>
#include <type_traits>
#include <typeindex>
#include "event.h"


namespace brk {

template<typename T, typename = std::enable_if_t<std::is_base_of_v<Event, T>>>
// 观察者模式
using Observer = std::function<void(const T&)>;

class EventDispatcher {
    private:
    std::map<std::type_index, std::vector<Observer<Event>>> observers;
    public:
    template<typename T, typename = std::enable_if_t<std::is_base_of_v<Event, T>>>
    void RegisterObserver(Observer<T> observer) {
        observers[std::type_index(typeid(T))].push_back(
            [observer](const Event& event) {
                observer(static_cast<const T&>(event));
            });
    }

    void Dispatch(const Event& event);
};

extern EventDispatcher * g_eventDispatcher;
#define BRK_REGISTER_OBSERVER(T, observer) g_eventDispatcher->RegisterObserver<T>(observer)
#define BRK_DISPATCH(event) g_eventDispatcher->Dispatch(event)
}