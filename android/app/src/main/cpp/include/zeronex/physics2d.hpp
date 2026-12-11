#pragma once
#include "scene.hpp"
#include <utility>
#include <vector>

namespace zeronex {

struct CollisionEvent {
    uint32_t entityA{0};
    uint32_t entityB{0};
    bool isTrigger{false};
};

class Physics2DWorld {
public:
    std::vector<CollisionEvent> step(Scene& scene, float dt);
};

} // namespace zeronex
