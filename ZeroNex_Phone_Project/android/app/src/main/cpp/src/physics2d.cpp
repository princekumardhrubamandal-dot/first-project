#include "zeronex/physics2d.hpp"
#include <algorithm>
#include <cmath>

namespace zeronex {

std::vector<CollisionEvent> Physics2DWorld::step(Scene& scene, float dt) {
    std::vector<CollisionEvent> events;
    if (dt <= 0.0f) return events;

    const float clampedDt = std::min(dt, 0.05f);

    for (auto& e : scene.entities) {
        if (!e.active) continue;
        e.grounded = false;
        if (e.bodyType == BodyType::Dynamic) {
            e.velocity.y += scene.gravityY * clampedDt;
            e.position.x += e.velocity.x * clampedDt;
            e.position.y += e.velocity.y * clampedDt;
        }
    }

    const size_t n = scene.entities.size();
    for (size_t i = 0; i < n; ++i) {
        Entity& a = scene.entities[i];
        if (!a.active || a.bodyType == BodyType::None) continue;

        for (size_t j = i + 1; j < n; ++j) {
            Entity& b = scene.entities[j];
            if (!b.active || b.bodyType == BodyType::None) continue;
            if (a.bodyType != BodyType::Dynamic && b.bodyType != BodyType::Dynamic) continue;

            const float halfAx = std::abs(a.scale.x) * 0.5f;
            const float halfAy = std::abs(a.scale.y) * 0.5f;
            const float halfBx = std::abs(b.scale.x) * 0.5f;
            const float halfBy = std::abs(b.scale.y) * 0.5f;

            const float dx = b.position.x - a.position.x;
            const float dy = b.position.y - a.position.y;
            const float overlapX = (halfAx + halfBx) - std::abs(dx);
            const float overlapY = (halfAy + halfBy) - std::abs(dy);

            if (overlapX > 0.0f && overlapY > 0.0f) {
                const bool trig = a.isTrigger || b.isTrigger;
                events.push_back({a.id, b.id, trig});
                if (trig) continue;

                auto resolve = [&](Entity& dyn, const Entity& other, float signX, float signY) {
                    if (overlapX < overlapY) {
                        dyn.position.x += signX * overlapX;
                        dyn.velocity.x = -dyn.velocity.x * std::max(dyn.restitution, other.restitution);
                    } else {
                        dyn.position.y += signY * overlapY;
                        if (signY > 0.0f && dyn.velocity.y < 0.0f) {
                            dyn.grounded = true;
                        }
                        if (std::abs(dyn.velocity.y) < 0.55f) {
                            dyn.velocity.y = 0.0f;
                        } else {
                            dyn.velocity.y = -dyn.velocity.y * std::max(dyn.restitution, other.restitution);
                        }
                    }
                };

                if (a.bodyType == BodyType::Dynamic && b.bodyType != BodyType::Dynamic) {
                    resolve(a, b, dx > 0.0f ? -1.0f : 1.0f, dy > 0.0f ? -1.0f : 1.0f);
                } else if (b.bodyType == BodyType::Dynamic && a.bodyType != BodyType::Dynamic) {
                    resolve(b, a, dx > 0.0f ? 1.0f : -1.0f, dy > 0.0f ? 1.0f : -1.0f);
                } else {
                    const float push = overlapY * 0.5f;
                    if (dy > 0.0f) {
                        a.position.y -= push;
                        b.position.y += push;
                    } else {
                        a.position.y += push;
                        b.position.y -= push;
                    }
                }
            }
        }
    }
    return events;
}

} // namespace zeronex
