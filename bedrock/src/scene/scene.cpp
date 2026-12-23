#include "scene.h"
#include "component.h"

namespace brk {
    void Scene::CreateEntityWithUUid(const UUid& uuid) {
        auto entt_id = m_registry.create();
        m_registry.emplace<IDComponent>(entt_id, IDComponent{uuid});

        auto entity = Entity(entt_id, this);
        m_entities.emplace(uuid, entity);
    }
}
