#pragma once
#include <entt/entity/registry.hpp>
#include "../asset/uuid.h"
#include <unordered_map>

namespace brk {


    class Entity;

    class Scene {
    public:
        void CreateEntityWithUUid(const UUid& uuid);
    protected:
        entt::registry m_registry;
        std::unordered_map<UUid, Entity> m_entities;

        friend class Entity;
    };

    class Entity {
    public:
    Entity(entt::entity handle, Scene* scene): m_handle(handle), m_scene(scene){}
    template<typename T, typename ...Args>
    void AddComponent(Args&& ...args) {
        if (!m_scene) return;
        m_scene->m_registry.emplace<T>(m_handle, std::forward<Args>(args)...);
    }

    template<typename T>
    T& GetComponent() {
        return m_scene->m_registry.get<T>(m_handle);
    }


    protected:
        entt::entity m_handle = entt::null;
        Scene * m_scene = nullptr;
    };
}
