#pragma once


namespace brk {
    
enum class EventType {
    None = 0,
    MouseScroll,
    MouseButton,
    MouseMoved,
    WindowResize,
    WindowClose,
    KeyboardEvent,
};

class Event {
    public:
    virtual ~Event() = default;
    
    void markHandled() { m_isHandled = true; }
    bool isHandled() const { return m_isHandled; }
    virtual EventType GetEventType() const { return m_eventType; }
    protected:

    bool m_isHandled = false;
    EventType m_eventType = EventType::None;
};

}