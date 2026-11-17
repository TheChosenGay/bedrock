#pragma once


namespace brk {

#define BRK_EVENT_ENUM_TYPE(T) public:\

class Event {
    public:
    virtual ~Event() = default;
};

}