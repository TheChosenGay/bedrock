#include "oth_camera.h"

namespace brk { 
    OthroCamera::OthroCamera(glm::vec3 position, float near, float far)
        : m_position(position), m_near(near), m_far(far) {
        RecalculateViewProjection();
    };
}
