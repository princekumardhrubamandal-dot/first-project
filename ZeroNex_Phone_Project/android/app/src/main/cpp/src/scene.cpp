#include "zeronex/scene.hpp"
#include <algorithm>

namespace zeronex {

namespace {
std::string kind_to_str(PrimitiveKind k) {
    switch (k) {
        case PrimitiveKind::Sprite2D: return "Sprite2D";
        case PrimitiveKind::GroundPlane: return "GroundPlane";
        default: return "Box3D";
    }
}

PrimitiveKind str_to_kind(const std::string& s) {
    if (s == "Sprite2D") return PrimitiveKind::Sprite2D;
    if (s == "GroundPlane") return PrimitiveKind::GroundPlane;
    return PrimitiveKind::Box3D;
}

std::string body_to_str(BodyType b) {
    switch (b) {
        case BodyType::Static: return "Static";
        case BodyType::Dynamic: return "Dynamic";
        case BodyType::Kinematic: return "Kinematic";
        default: return "None";
    }
}

BodyType str_to_body(const std::string& s) {
    if (s == "Static") return BodyType::Static;
    if (s == "Dynamic") return BodyType::Dynamic;
    if (s == "Kinematic") return BodyType::Kinematic;
    return BodyType::None;
}

JsonValue vec3_to_json(const Vec3& v) {
    return JsonArray{v.x, v.y, v.z};
}

Vec3 json_to_vec3(const JsonValue& j, Vec3 def) {
    if (auto* a = j.as_array(); a && a->size() >= 3) {
        return {(*a)[0].as_float(def.x), (*a)[1].as_float(def.y), (*a)[2].as_float(def.z)};
    }
    return def;
}

JsonValue color_to_json(const Color& c) {
    return JsonArray{c.r, c.g, c.b, c.a};
}

Color json_to_color(const JsonValue& j, Color def) {
    if (auto* a = j.as_array(); a && a->size() >= 4) {
        return {(*a)[0].as_float(def.r), (*a)[1].as_float(def.g), (*a)[2].as_float(def.b), (*a)[3].as_float(def.a)};
    }
    return def;
}
} // namespace

Entity* Scene::find_by_id(uint32_t id) {
    for (auto& e : entities) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

const Entity* Scene::find_by_id(uint32_t id) const {
    for (const auto& e : entities) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

Entity& Scene::add_entity(const std::string& entityName, PrimitiveKind kind) {
    Entity e;
    e.id = nextEntityId++;
    e.name = entityName;
    e.kind = kind;
    entities.push_back(e);
    return entities.back();
}

bool Scene::remove_entity(uint32_t id) {
    auto it = std::remove_if(entities.begin(), entities.end(), [id](const Entity& e) {
        return e.id == id;
    });
    if (it == entities.end()) return false;
    entities.erase(it, entities.end());
    return true;
}

JsonValue Scene::to_json() const {
    JsonObject root;
    root["formatVersion"] = 1;
    root["name"] = name;
    root["mode"] = mode;
    root["skyColor"] = color_to_json(skyColor);
    root["cameraPos"] = vec3_to_json(cameraPos);
    root["cameraTarget"] = vec3_to_json(cameraTarget);
    root["gravityY"] = gravityY;
    root["nextEntityId"] = static_cast<int>(nextEntityId);

    JsonArray arr;
    for (const auto& e : entities) {
        JsonObject je;
        je["id"] = static_cast<int>(e.id);
        je["parentId"] = static_cast<int>(e.parentId);
        je["name"] = e.name;
        je["active"] = e.active;
        je["position"] = vec3_to_json(e.position);
        je["rotation"] = vec3_to_json(e.rotation);
        je["scale"] = vec3_to_json(e.scale);
        je["kind"] = kind_to_str(e.kind);
        je["color"] = color_to_json(e.color);
        je["bodyType"] = body_to_str(e.bodyType);
        je["velocity"] = JsonArray{e.velocity.x, e.velocity.y};
        je["mass"] = e.mass;
        je["restitution"] = e.restitution;
        je["isTrigger"] = e.isTrigger;

        JsonArray rules;
        for (const auto& r : e.logic) {
            JsonObject jr;
            jr["trigger"] = r.trigger;
            jr["action"] = r.action;
            jr["paramA"] = r.paramA;
            jr["paramB"] = r.paramB;
            rules.push_back(std::move(jr));
        }
        je["logic"] = std::move(rules);
        arr.push_back(std::move(je));
    }
    root["entities"] = std::move(arr);
    return JsonValue(std::move(root));
}

Scene Scene::from_json(const JsonValue& j) {
    Scene s;
    s.name = j.get("name").as_string("MainScene");
    s.mode = j.get("mode").as_string("Hybrid2D3D");
    s.skyColor = json_to_color(j.get("skyColor"), s.skyColor);
    s.cameraPos = json_to_vec3(j.get("cameraPos"), s.cameraPos);
    s.cameraTarget = json_to_vec3(j.get("cameraTarget"), s.cameraTarget);
    s.gravityY = j.get("gravityY").as_float(-14.0f);
    s.nextEntityId = static_cast<uint32_t>(std::max(1, j.get("nextEntityId").as_int(1)));

    uint32_t maxId = 0;
    if (auto* arr = j.get("entities").as_array()) {
        for (const auto& item : *arr) {
            Entity e;
            e.id = static_cast<uint32_t>(std::max(1, item.get("id").as_int(1)));
            maxId = std::max(maxId, e.id);
            e.parentId = static_cast<uint32_t>(std::max(0, item.get("parentId").as_int(0)));
            e.name = item.get("name").as_string("Entity");
            e.active = item.get("active").as_bool(true);
            e.position = json_to_vec3(item.get("position"), e.position);
            e.rotation = json_to_vec3(item.get("rotation"), e.rotation);
            e.scale = json_to_vec3(item.get("scale"), e.scale);
            e.kind = str_to_kind(item.get("kind").as_string("Box3D"));
            e.color = json_to_color(item.get("color"), e.color);
            e.bodyType = str_to_body(item.get("bodyType").as_string("None"));
            if (auto* va = item.get("velocity").as_array(); va && va->size() >= 2) {
                e.velocity = {(*va)[0].as_float(0.0f), (*va)[1].as_float(0.0f)};
            }
            e.mass = item.get("mass").as_float(1.0f);
            e.restitution = item.get("restitution").as_float(0.35f);
            e.isTrigger = item.get("isTrigger").as_bool(false);

            if (auto* la = item.get("logic").as_array()) {
                for (const auto& rItem : *la) {
                    LogicRule r;
                    r.trigger = rItem.get("trigger").as_string("OnUpdate");
                    r.action = rItem.get("action").as_string("None");
                    r.paramA = rItem.get("paramA").as_float(0.0f);
                    r.paramB = rItem.get("paramB").as_float(0.0f);
                    e.logic.push_back(std::move(r));
                }
            }
            s.entities.push_back(std::move(e));
        }
    }
    if (s.nextEntityId <= maxId) s.nextEntityId = maxId + 1;
    return s;
}

Scene Scene::create_default_hybrid_demo() {
    Scene s;
    s.name = "NeonHopperDemo";
    s.mode = "Hybrid2D3D";

    Entity& floor = s.add_entity("NeonFloor", PrimitiveKind::GroundPlane);
    floor.position = {0.0f, -2.0f, 0.0f};
    floor.scale = {10.0f, 0.6f, 4.0f};
    floor.color = {0.10f, 0.16f, 0.25f, 1.0f};
    floor.bodyType = BodyType::Static;

    Entity& player = s.add_entity("PlayerCube", PrimitiveKind::Box3D);
    player.position = {-1.8f, 1.5f, 0.0f};
    player.scale = {0.9f, 0.9f, 0.9f};
    player.color = {0.0f, 0.83f, 1.0f, 1.0f};
    player.bodyType = BodyType::Dynamic;
    player.restitution = 0.45f;
    player.logic.push_back({"OnTouchTap", "JumpImpulse", 7.2f, 0.0f});
    player.logic.push_back({"OnUpdate", "RotateY", 45.0f, 0.0f});

    Entity& platform = s.add_entity("PatrolPlatform", PrimitiveKind::Box3D);
    platform.position = {1.8f, -0.4f, 0.0f};
    platform.scale = {2.2f, 0.45f, 1.4f};
    platform.color = {0.18f, 0.92f, 0.68f, 1.0f};
    platform.bodyType = BodyType::Kinematic;
    platform.logic.push_back({"OnUpdate", "PatrolX", 1.8f, 1.5f});

    Entity& badge2d = s.add_entity("HUD_SpriteMarker", PrimitiveKind::Sprite2D);
    badge2d.position = {0.0f, 2.3f, -1.5f};
    badge2d.scale = {1.4f, 0.5f, 1.0f};
    badge2d.color = {1.0f, 0.42f, 0.62f, 1.0f};
    badge2d.logic.push_back({"OnCollision", "BounceColor", 0.0f, 0.0f});

    return s;
}

} // namespace zeronex
