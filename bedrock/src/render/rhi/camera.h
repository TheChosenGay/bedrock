#pragma once
#include <glm/glm.hpp>

namespace brk {
    enum class CameraType {
        Orthographic,
        Perspective
    };

    class Camera {
    public:
        virtual void SetPosition(const glm::vec3& position) = 0;
        virtual glm::vec3 GetPosition() const = 0;
        virtual const glm::mat4 GetViewProjection() const = 0;
        virtual void SetViewportSize(int width, int height) {}
        virtual ~Camera() = default;
    };
}
