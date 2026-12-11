#pragma once
#include "json_min.hpp"
#include "math.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace zeronex {

enum class PrimitiveKind {
    Sprite2D = 0,
    Box3D = 1,
    GroundPlane = 2
};

enum class BodyType {
    None = 0,
    Static = 1,
    Dynamic = 2,
    Kinematic = 3
};

struct LogicRule {
    std::string trigger{"OnUpdate"};   // OnStart | OnUpdate | OnTouchTap | OnCollision
    std::string action{"None"};       // RotateY | JumpImpulse | MoveHorizontal | BounceColor | PatrolX
    float paramA{0.0f};
    float paramB{0.0f};
};

struct Entity {
    uint32_t id{1};
    uint32_t parentId{0};
    std::string name{"Entity"};
    bool active{true};

    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 rotation{0.0f, 0.0f, 0.0f};
    Vec3 scale{1.0f, 1.0f, 1.0f};

    PrimitiveKind kind{PrimitiveKind::Box3D};
    Color color{0.0f, 0.83f, 1.0f, 1.0f};

    BodyType bodyType{BodyType::None};
    Vec2 velocity{0.0f, 0.0f};
    float mass{1.0f};
    float restitution{0.35f};
    bool isTrigger{false};
    bool grounded{false};

    std::vector<LogicRule> logic;
};

struct Scene {
    std::string name{"MainScene"};
    std::string mode{"Hybrid2D3D"}; // 2D | 3D | Hybrid2D3D
    Color skyColor{0.04f, 0.06f, 0.11f, 1.0f};
    Vec3 cameraPos{0.0f, 2.2f, 9.5f};
    Vec3 cameraTarget{0.0f, 0.4f, 0.0f};
    float gravityY{-14.0f};
    uint32_t nextEntityId{1};
    std::vector<Entity> entities;

    Entity* find_by_id(uint32_t id);
    const Entity* find_by_id(uint32_t id) const;
    Entity& add_entity(const std::string& entityName, PrimitiveKind kind);
    bool remove_entity(uint32_t id);

    JsonValue to_json() const;
    static Scene from_json(const JsonValue& j);
    static Scene create_default_hybrid_demo();
};

} // namespace zeronex
