#include "zeronex/engine.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace zeronex {

Engine::Engine(std::unique_ptr<IRenderer> renderer)
    : renderer_(std::move(renderer)) {
    scene_ = Scene::create_default_hybrid_demo();
    if (!scene_.entities.empty()) {
        selectedEntityId_ = scene_.entities[1 < scene_.entities.size() ? 1 : 0].id;
    }
}

bool Engine::init(bool isLowRamDevice) {
    std::lock_guard<std::mutex> lock(mutex_);
    quality_ = isLowRamDevice ? QualityPreset::Low : QualityPreset::Medium;
    bool ok = renderer_->initialize();
    renderer_->set_quality(quality_);
    log(isLowRamDevice
        ? "[ZeroNex] Initialized in Low-RAM mode (PowerVR/3GB profile, 0.75x scale)."
        : "[ZeroNex] Initialized in Medium profile.");
    return ok;
}

void Engine::resize(int width, int height) {
    std::lock_guard<std::mutex> lock(mutex_);
    renderer_->resize(width, height);
}

void Engine::shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    renderer_->shutdown();
}

void Engine::log(const std::string& msg) {
    consoleLogs_.push_back(msg);
    if (consoleLogs_.size() > 80) consoleLogs_.erase(consoleLogs_.begin());
}

void Engine::push_undo_snapshot() {
    undoStack_.push_back(scene_.to_json().dump());
    if (undoStack_.size() > 25) undoStack_.pop_front();
    redoStack_.clear();
}

bool Engine::undo() {
    if (playing_ || undoStack_.empty()) return false;
    redoStack_.push_back(scene_.to_json().dump());
    auto parsed = JsonParser::parse(undoStack_.back());
    undoStack_.pop_back();
    if (!parsed) return false;
    scene_ = Scene::from_json(*parsed);
    return true;
}

bool Engine::redo() {
    if (playing_ || redoStack_.empty()) return false;
    undoStack_.push_back(scene_.to_json().dump());
    auto parsed = JsonParser::parse(redoStack_.back());
    redoStack_.pop_back();
    if (!parsed) return false;
    scene_ = Scene::from_json(*parsed);
    return true;
}

void Engine::on_touch(int action, float /*x*/, float /*y*/) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (action == 0) { // ACTION_DOWN
        pendingTap_ = true;
    }
}

void Engine::apply_logic(float dt, const std::vector<CollisionEvent>& collisions, bool tapped) {
    for (auto& e : scene_.entities) {
        if (!e.active) continue;
        bool collided = false;
        for (const auto& c : collisions) {
            if (c.entityA == e.id || c.entityB == e.id) {
                collided = true;
                break;
            }
        }

        for (const auto& r : e.logic) {
            const bool fire =
                (r.trigger == "OnUpdate") ||
                (r.trigger == "OnTouchTap" && tapped) ||
                (r.trigger == "OnCollision" && collided);
            if (!fire) continue;

            if (r.action == "RotateY") {
                e.rotation.y += r.paramA * dt;
            } else if (r.action == "JumpImpulse") {
                e.velocity.y = r.paramA;
            } else if (r.action == "MoveHorizontal") {
                e.position.x += r.paramA * dt;
            } else if (r.action == "PatrolX") {
                const float center = r.paramA;
                const float amp = r.paramB;
                e.position.x = center + std::sin(elapsedPlayTime_ * 1.8f) * amp;
            } else if (r.action == "BounceColor") {
                e.color.r = 1.0f - e.color.r;
                e.color.b = 0.4f + 0.5f * std::sin(elapsedPlayTime_ * 4.0f);
            }
        }
    }
}

long Engine::read_rss_kb() const {
    std::ifstream f("/proc/self/statm");
    long sizePages = 0, residentPages = 0;
    if (f >> sizePages >> residentPages) {
        return residentPages * 4; // 4 KB page size on ARM64 Android/Linux
    }
    return 0;
}

std::string Engine::step(float dt) {
    std::lock_guard<std::mutex> lock(mutex_);
    const float safeDt = std::clamp(dt, 0.001f, 0.05f);
    smoothedFps_ = smoothedFps_ * 0.9f + (1.0f / safeDt) * 0.1f;

    const bool tapNow = pendingTap_;
    pendingTap_ = false;

    if (playing_ && !paused_) {
        elapsedPlayTime_ += safeDt;
        auto events = physics_.step(scene_, safeDt);
        apply_logic(safeDt, events, tapNow);
    }

    lastStats_ = renderer_->render(scene_, selectedEntityId_);

    JsonObject status;
    status["fps"] = static_cast<int>(smoothedFps_ + 0.5f);
    status["drawCalls"] = static_cast<int>(lastStats_.drawCalls);
    status["entities"] = static_cast<int>(scene_.entities.size());
    status["rssKb"] = static_cast<int>(read_rss_kb());
    status["playing"] = playing_;
    status["paused"] = paused_;
    status["selectedId"] = static_cast<int>(selectedEntityId_);

    JsonArray logs;
    for (const auto& l : consoleLogs_) logs.push_back(l);
    status["logs"] = std::move(logs);
    consoleLogs_.clear();

    return JsonValue(std::move(status)).dump();
}

std::string Engine::dispatch_json(const std::string& cmdJson) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto parsed = JsonParser::parse(cmdJson);
    if (!parsed || !parsed->is_object()) {
        return JsonValue(JsonObject{{"ok", false}, {"error", "Invalid JSON"}}).dump();
    }

    const std::string cmd = parsed->get("cmd").as_string();
    JsonObject res;
    res["ok"] = true;

    if (cmd == "get_scene") {
        res["scene"] = scene_.to_json();
    } else if (cmd == "load_scene") {
        if (!playing_) push_undo_snapshot();
        scene_ = Scene::from_json(parsed->get("scene"));
        selectedEntityId_ = scene_.entities.empty() ? 0 : scene_.entities.front().id;
        log("[Scene] Loaded '" + scene_.name + "' (" + std::to_string(scene_.entities.size()) + " entities).");
    } else if (cmd == "new_demo_scene") {
        if (!playing_) push_undo_snapshot();
        scene_ = Scene::create_default_hybrid_demo();
        selectedEntityId_ = scene_.entities.size() > 1 ? scene_.entities[1].id : 1;
        log("[Scene] Reset to NeonHopperDemo.");
    } else if (cmd == "select_entity") {
        selectedEntityId_ = static_cast<uint32_t>(parsed->get("id").as_int(0));
    } else if (cmd == "add_entity") {
        if (playing_) {
            res["ok"] = false;
            res["error"] = "Stop runtime before editing hierarchy.";
        } else {
            push_undo_snapshot();
            std::string name = parsed->get("name").as_string("NewObject");
            std::string kindStr = parsed->get("kind").as_string("Box3D");
            PrimitiveKind kind = kindStr == "Sprite2D" ? PrimitiveKind::Sprite2D : PrimitiveKind::Box3D;
            Entity& e = scene_.add_entity(name, kind);
            e.position = {0.0f, 1.5f, 0.0f};
            e.bodyType = BodyType::Dynamic;
            selectedEntityId_ = e.id;
            log("[Hierarchy] Added " + e.name + " (#" + std::to_string(e.id) + ")");
            res["entityId"] = static_cast<int>(e.id);
        }
    } else if (cmd == "delete_selected") {
        if (!playing_ && selectedEntityId_ != 0) {
            push_undo_snapshot();
            if (scene_.remove_entity(selectedEntityId_)) {
                log("[Hierarchy] Removed entity #" + std::to_string(selectedEntityId_));
                selectedEntityId_ = scene_.entities.empty() ? 0 : scene_.entities.front().id;
            }
        }
    } else if (cmd == "update_entity") {
        uint32_t id = static_cast<uint32_t>(parsed->get("id").as_int(0));
        if (Entity* e = scene_.find_by_id(id)) {
            if (!playing_) push_undo_snapshot();
            if (!parsed->get("name").is_null()) e->name = parsed->get("name").as_string(e->name);
            if (auto* p = parsed->get("position").as_array(); p && p->size() >= 3) {
                e->position = {(*p)[0].as_float(), (*p)[1].as_float(), (*p)[2].as_float()};
            }
            if (auto* s = parsed->get("scale").as_array(); s && s->size() >= 3) {
                e->scale = {(*s)[0].as_float(1.0f), (*s)[1].as_float(1.0f), (*s)[2].as_float(1.0f)};
            }
            if (!parsed->get("bodyType").is_null()) {
                std::string bt = parsed->get("bodyType").as_string("None");
                if (bt == "Static") e->bodyType = BodyType::Static;
                else if (bt == "Dynamic") e->bodyType = BodyType::Dynamic;
                else if (bt == "Kinematic") e->bodyType = BodyType::Kinematic;
                else e->bodyType = BodyType::None;
            }
        }
    } else if (cmd == "add_logic_rule") {
        uint32_t id = static_cast<uint32_t>(parsed->get("id").as_int(0));
        if (Entity* e = scene_.find_by_id(id)) {
            if (!playing_) push_undo_snapshot();
            e->logic.push_back({
                parsed->get("trigger").as_string("OnUpdate"),
                parsed->get("action").as_string("RotateY"),
                parsed->get("paramA").as_float(45.0f),
                parsed->get("paramB").as_float(0.0f)
            });
            log("[Logic] Attached rule to " + e->name);
        }
    } else if (cmd == "play") {
        if (!playing_) {
            editSnapshot_ = scene_;
            playing_ = true;
            paused_ = false;
            elapsedPlayTime_ = 0.0f;
            log("[Runtime] PLAY started.");
        } else {
            paused_ = false;
        }
    } else if (cmd == "pause") {
        if (playing_) {
            paused_ = !paused_;
            log(paused_ ? "[Runtime] PAUSED." : "[Runtime] RESUMED.");
        }
    } else if (cmd == "stop") {
        if (playing_) {
            scene_ = editSnapshot_;
            playing_ = false;
            paused_ = false;
            log("[Runtime] STOPPED. Scene restored to edit state.");
        }
    } else if (cmd == "undo") {
        res["ok"] = undo();
    } else if (cmd == "redo") {
        res["ok"] = redo();
    } else if (cmd == "set_quality") {
        int q = std::clamp(parsed->get("preset").as_int(1), 0, 4);
        quality_ = static_cast<QualityPreset>(q);
        renderer_->set_quality(quality_);
        log("[Renderer] Quality preset set to " + std::to_string(q));
    } else {
        res["ok"] = false;
        res["error"] = "Unknown command: " + cmd;
    }

    res["scene"] = scene_.to_json();
    return JsonValue(std::move(res)).dump();
}

} // namespace zeronex
