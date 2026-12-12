#pragma once
#include "camera.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


namespace brk {
    // othrotic camerat
    class OthroCamera : public Camera {
    public:
        OthroCamera(glm::vec3 position, float near= -1.0f, float far = 100.0f);

        virtual void SetPosition(const glm::vec3& position) override{
            m_position = position;
            RecalculateViewProjection();
        }
        virtual glm::vec3 GetPosition() const override {
            return m_position;
        }

        virtual const glm::mat4 GetViewProjection() const override{
            return m_viewProjection;
        }

    private:
        void RecalculateViewProjection() {
            glm::mat4 view = glm::translate(glm::mat4(1.0f), m_position);
            glm::mat4 projection = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, m_near, m_far);
            m_viewProjection = projection * view;
        }
    private:
        glm::vec3 m_position;
        float m_near, m_far;
        glm::mat4 m_viewProjection;
    };
}
