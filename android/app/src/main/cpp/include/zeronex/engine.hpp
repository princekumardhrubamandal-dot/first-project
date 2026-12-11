#pragma once
#include "physics2d.hpp"
#include "renderer.hpp"
#include "scene.hpp"
#include <deque>
#include <memory>
#include <mutex>
#include <string>

namespace zeronex {

class Engine {
public:
    explicit Engine(std::unique_ptr<IRenderer> renderer);

    bool init(bool isLowRamDevice);
    void resize(int width, int height);
    void shutdown();

    // Returns JSON status frame snapshot (FPS, RAM KB, selected entity, play mode)
    std::string step(float dt);
    void on_touch(int action, float x, float y);
    std::string dispatch_json(const std::string& cmdJson);

    // Direct C++ accessors for automated unit testing
    Scene& active_scene() { return scene_; }
    bool is_playing() const { return playing_; }
    bool undo();
    bool redo();

private:
    void push_undo_snapshot();
    void apply_logic(float dt, const std::vector<CollisionEvent>& collisions, bool tapped);
    long read_rss_kb() const;

    std::unique_ptr<IRenderer> renderer_;
    Physics2DWorld physics_;
    Scene scene_;
    Scene editSnapshot_;

    bool playing_{false};
    bool paused_{false};
    float elapsedPlayTime_{0.0f};
    bool pendingTap_{false};
    uint32_t selectedEntityId_{0};
    QualityPreset quality_{QualityPreset::Low};

    std::deque<std::string> undoStack_;
    std::deque<std::string> redoStack_;
    std::vector<std::string> consoleLogs_;
    RenderStats lastStats_;
    float smoothedFps_{60.0f};
    std::mutex mutex_;

    void log(const std::string& msg);
};

} // namespace zeronex
