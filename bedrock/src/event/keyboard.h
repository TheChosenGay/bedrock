#pragma once
#include "event.h"


namespace brk {
    class KeyboardEvent : public Event {
        public:
        KeyboardEvent(int keyCode): m_keyCode(keyCode) {
            m_eventType = EventType::Keyboard;
        }
        int GetKeyCode() const {return m_keyCode;}

        private:
        int m_keyCode;
    };
}