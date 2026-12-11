#pragma once
#include "scene.hpp"
#include <cstdint>

namespace zeronex {

enum class QualityPreset {
    VeryLow = 0,
    Low = 1,
    Medium = 2,
    High = 3,
    Ultra = 4
};

struct RenderStats {
    uint32_t drawCalls{0};
    uint32_t renderedEntities{0};
    float resolutionScale{1.0f};
    int renderWidth{0};
    int renderHeight{0};
};

class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual bool initialize() = 0;
    virtual void resize(int width, int height) = 0;
    virtual void set_quality(QualityPreset preset) = 0;
    virtual RenderStats render(const Scene& scene, uint32_t selectedEntityId) = 0;
    virtual void shutdown() = 0;
};

class NullRenderer final : public IRenderer {
public:
    bool initialize() override { return true; }
    void resize(int width, int height) override { w_ = width; h_ = height; }
    void set_quality(QualityPreset preset) override { preset_ = preset; }
    RenderStats render(const Scene& scene, uint32_t) override {
        return {static_cast<uint32_t>(scene.entities.size()), static_cast<uint32_t>(scene.entities.size()), 1.0f, w_, h_};
    }
    void shutdown() override {}
private:
    int w_{720}, h_{1280};
    QualityPreset preset_{QualityPreset::Low};
};

} // namespace zeronex
