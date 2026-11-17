#pragma once


namespace brk {
enum class EventType {
    None,
    Keyboard,
    Mouse,
};


class Event {
    public:
    EventType GetEventType() const {return m_eventType;}
    virtual ~Event() = default;
    protected:
    EventType m_eventType;
};

}