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

// 现在这些做，event dispatcher 是全局的，持有的Observer内部很可能捕获了其他的生命周期不足的对象
// 这里要看下怎么处理
extern EventDispatcher * g_eventDispatcher;
#define BRK_REGISTER_OBSERVER(T, observer) g_eventDispatcher->RegisterObserver<T>(observer)
#define BRK_DISPATCH(event) g_eventDispatcher->Dispatch(event)
}
