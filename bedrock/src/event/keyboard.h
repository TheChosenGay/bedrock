#pragma once
#include "event.h"


namespace brk {
    class KeyboardEvent : public Event {
        public:
        KeyboardEvent(int keyCode): m_keyCode(keyCode) {
        }
        int GetKeyCode() const {return m_keyCode;}

        BRK_EVENT_ENUM_TYPE(Keyboard);

        private:
        int m_keyCode;
    };
}