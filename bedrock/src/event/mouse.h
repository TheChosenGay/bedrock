#pragma once
#include "event.h"


namespace brk {
    class MouseEvent : public Event {
        public:
        MouseEvent(double x, double y): m_x(x), m_y(y) {
        }
        
        double GetX() const {return m_x;}
        double GetY() const {return m_y;}

        protected:
        double m_x;
        double m_y;
    };
    

    class MouseButtonEvent: public MouseEvent {
        public:
        MouseButtonEvent(double x, double y, int button, bool isPressed): MouseEvent(x, y), m_button(button), m_isPressed(isPressed) {
        }
        int GetButton() const {return m_button;}
        bool IsPressed() const {return m_isPressed;}
        virtual EventType GetEventType() const override { return EventType::MouseButton; }
        protected:
        int m_button;
        bool m_isPressed;
    };
    
    class MouseScrollEvent: public MouseEvent {
        public:
        MouseScrollEvent(double x, double y, double scrollX, double scrollY): MouseEvent(x, y), m_scrollX(scrollX), m_scrollY(scrollY) {}
        double GetScrollX() const {return m_scrollX;}
        double GetScrollY() const {return m_scrollY;}
        virtual EventType GetEventType() const override { return EventType::MouseScroll; }
        protected:
        double m_scrollX;
        double m_scrollY;
    };
    
    class MouseMovedEvent: public MouseEvent {
        public:
        MouseMovedEvent(double x, double y): MouseEvent(x, y) {}
        double GetX() const {return m_x;}
        double GetY() const {return m_y;}
        virtual EventType GetEventType() const override { return EventType::MouseMoved; }
        protected:
        double m_x;
        double m_y;
    };
}