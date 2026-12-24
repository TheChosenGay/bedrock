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

        virtual void SetViewportSize(int width, int height) override {
            if (width <= 0 || height <= 0) {
                return;
            }
            m_viewportWidth = width;
            m_viewportHeight = height;
            RecalculateViewProjection();
        }

    private:
        void RecalculateViewProjection() {
            glm::mat4 view = glm::translate(glm::mat4(1.0f), m_position);
            float aspect = static_cast<float>(m_viewportWidth) / static_cast<float>(m_viewportHeight);
            float halfHeight = 1.0f;
            float halfWidth = halfHeight * aspect;
            glm::mat4 projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, m_near, m_far);
            m_viewProjection = projection * view;
        }
    private:
        glm::vec3 m_position;
        float m_near, m_far;
        int m_viewportWidth = 1;
        int m_viewportHeight = 1;
        glm::mat4 m_viewProjection;
    };
}
