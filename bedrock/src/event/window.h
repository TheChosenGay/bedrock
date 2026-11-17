#pragma once
#include "event.h"

namespace brk {
    class WindowResizeEvent : public Event {
        public:
        WindowResizeEvent(int width, int height): m_width(width), m_height(height) {
        }
        int GetWidth() const {return m_width;}
        int GetHeight() const {return m_height;}
        protected:
        int m_width;
        int m_height;
        

        BRK_EVENT_ENUM_TYPE(Window);
    };

    class WindowCloseEvent : public Event {
        public:
        WindowCloseEvent() {
        }
        protected:
        BRK_EVENT_ENUM_TYPE(Window);
    };
}