#include "zeronex/renderer.hpp"
#include <GLES3/gl3.h>
#include <algorithm>
#include <vector>

namespace zeronex {

namespace {
constexpr const char* kVertexShader = R"(#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
uniform mat4 uMVP;
uniform mat4 uModel;
out vec3 vNormal;
void main() {
    vNormal = mat3(uModel) * aNormal;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)";

constexpr const char* kFragmentShader = R"(#version 300 es
precision mediump float;
in vec3 vNormal;
uniform vec4 uColor;
uniform float uHighlight;
out vec4 FragColor;
void main() {
    vec3 n = normalize(vNormal);
    vec3 lightDir = normalize(vec3(0.45, 0.85, 0.65));
    float diff = max(dot(n, lightDir), 0.0) * 0.72 + 0.28;
    vec3 col = uColor.rgb * diff + vec3(0.0, 0.35, 0.45) * uHighlight;
    FragColor = vec4(col, uColor.a);
}
)";

GLuint compile_shader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

// 36-vertex unit cube (position + normal)
constexpr float kCubeVertices[] = {
    // Front (+Z)
    -0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f, 0.5f, 0.5f,  0, 0, 1,
    -0.5f,-0.5f, 0.5f,  0, 0, 1,   0.5f, 0.5f, 0.5f,  0, 0, 1,  -0.5f, 0.5f, 0.5f,  0, 0, 1,
    // Back (-Z)
     0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f, 0.5f,-0.5f,  0, 0,-1,
     0.5f,-0.5f,-0.5f,  0, 0,-1,  -0.5f, 0.5f,-0.5f,  0, 0,-1,   0.5f, 0.5f,-0.5f,  0, 0,-1,
    // Left (-X)
    -0.5f,-0.5f,-0.5f, -1, 0, 0,  -0.5f,-0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f, 0.5f, -1, 0, 0,
    -0.5f,-0.5f,-0.5f, -1, 0, 0,  -0.5f, 0.5f, 0.5f, -1, 0, 0,  -0.5f, 0.5f,-0.5f, -1, 0, 0,
    // Right (+X)
     0.5f,-0.5f, 0.5f,  1, 0, 0,   0.5f,-0.5f,-0.5f,  1, 0, 0,   0.5f, 0.5f,-0.5f,  1, 0, 0,
     0.5f,-0.5f, 0.5f,  1, 0, 0,   0.5f, 0.5f,-0.5f,  1, 0, 0,   0.5f, 0.5f, 0.5f,  1, 0, 0,
    // Top (+Y)
    -0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f,-0.5f,  0, 1, 0,
    -0.5f, 0.5f, 0.5f,  0, 1, 0,   0.5f, 0.5f,-0.5f,  0, 1, 0,  -0.5f, 0.5f,-0.5f,  0, 1, 0,
    // Bottom (-Y)
    -0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f, 0.5f,  0,-1, 0,
    -0.5f,-0.5f,-0.5f,  0,-1, 0,   0.5f,-0.5f, 0.5f,  0,-1, 0,  -0.5f,-0.5f, 0.5f,  0,-1, 0,
};
} // namespace

class Gles3Renderer final : public IRenderer {
public:
    bool initialize() override {
        shutdown();
        GLuint vs = compile_shader(GL_VERTEX_SHADER, kVertexShader);
        GLuint fs = compile_shader(GL_FRAGMENT_SHADER, kFragmentShader);
        if (!vs || !fs) return false;

        program_ = glCreateProgram();
        glAttachShader(program_, vs);
        glAttachShader(program_, fs);
        glLinkProgram(program_);
        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint linked = 0;
        glGetProgramiv(program_, GL_LINK_STATUS, &linked);
        if (!linked) {
            shutdown();
            return false;
        }

        uMVP_ = glGetUniformLocation(program_, "uMVP");
        uModel_ = glGetUniformLocation(program_, "uModel");
        uColor_ = glGetUniformLocation(program_, "uColor");
        uHighlight_ = glGetUniformLocation(program_, "uHighlight");

        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vbo_);
        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kCubeVertices), kCubeVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
        glBindVertexArray(0);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        return true;
    }

    void resize(int width, int height) override {
        width_ = std::max(1, width);
        height_ = std::max(1, height);
    }

    void set_quality(QualityPreset preset) override {
        preset_ = preset;
        switch (preset) {
            case QualityPreset::VeryLow: scale_ = 0.60f; break;
            case QualityPreset::Low:     scale_ = 0.75f; break;
            case QualityPreset::Medium:  scale_ = 0.85f; break;
            case QualityPreset::High:    scale_ = 1.00f; break;
            case QualityPreset::Ultra:   scale_ = 1.00f; break;
        }
    }

    RenderStats render(const Scene& scene, uint32_t selectedEntityId) override {
        RenderStats stats;
        stats.resolutionScale = scale_;
        stats.renderWidth = width_;
        stats.renderHeight = height_;

        if (!program_) return stats;

        glViewport(0, 0, width_, height_);
        glClearColor(scene.skyColor.r, scene.skyColor.g, scene.skyColor.b, scene.skyColor.a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float aspect = static_cast<float>(width_) / static_cast<float>(std::max(1, height_));
        const Mat4 proj = Mat4::perspective(55.0f, aspect, 0.1f, 120.0f);
        const Mat4 view = Mat4::look_at(scene.cameraPos, scene.cameraTarget, {0.0f, 1.0f, 0.0f});
        const Mat4 vp = Mat4::multiply(proj, view);

        glUseProgram(program_);
        glBindVertexArray(vao_);

        for (const auto& e : scene.entities) {
            if (!e.active) continue;
            Vec3 renderScale = e.scale;
            if (e.kind == PrimitiveKind::Sprite2D) {
                renderScale.z = 0.08f; // Flat 2D quad card inside hybrid space
            }
            const Mat4 model = Mat4::trs(e.position, e.rotation, renderScale);
            const Mat4 mvp = Mat4::multiply(vp, model);

            glUniformMatrix4fv(uMVP_, 1, GL_FALSE, mvp.m.data());
            glUniformMatrix4fv(uModel_, 1, GL_FALSE, model.m.data());
            glUniform4f(uColor_, e.color.r, e.color.g, e.color.b, e.color.a);
            glUniform1f(uHighlight_, e.id == selectedEntityId ? 1.0f : 0.0f);

            glDrawArrays(GL_TRIANGLES, 0, 36);
            ++stats.drawCalls;
            ++stats.renderedEntities;
        }

        glBindVertexArray(0);
        return stats;
    }

    void shutdown() override {
        if (vbo_) { glDeleteBuffers(1, &vbo_); vbo_ = 0; }
        if (vao_) { glDeleteVertexArrays(1, &vao_); vao_ = 0; }
        if (program_) { glDeleteProgram(program_); program_ = 0; }
    }

private:
    GLuint program_{0}, vao_{0}, vbo_{0};
    GLint uMVP_{-1}, uModel_{-1}, uColor_{-1}, uHighlight_{-1};
    int width_{720}, height_{1280};
    QualityPreset preset_{QualityPreset::Low};
    float scale_{0.75f};
};

IRenderer* create_gles3_renderer() {
    return new Gles3Renderer();
}

} // namespace zeronex
