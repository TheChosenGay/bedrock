#pragma once
#include "event.h"


namespace brk {
    class KeyboardEvent : public Event {
        public:
        KeyboardEvent(int keyCode, bool isPressed): m_keyCode(keyCode), m_isPressed(isPressed) {
        }
        int GetKeyCode() const {return m_keyCode;}
        bool IsPressed() const {return m_isPressed;}
        virtual EventType GetEventType() const override { return EventType::KeyboardEvent; }

        private:
        int m_keyCode;
        bool m_isPressed;
    };
}