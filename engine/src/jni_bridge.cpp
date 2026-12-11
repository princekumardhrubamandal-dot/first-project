#include "zeronex/engine.hpp"
#include <jni.h>
#include <memory>
#include <string>

namespace zeronex {
IRenderer* create_gles3_renderer();
}

namespace {
std::unique_ptr<zeronex::Engine> g_engine;

std::string jstr_to_cpp(JNIEnv* env, jstring s) {
    if (!s) return "";
    const char* chars = env->GetStringUTFChars(s, nullptr);
    std::string out(chars ? chars : "");
    if (chars) env->ReleaseStringUTFChars(s, chars);
    return out;
}
} // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_zeronex_engine_NativeEngine_nativeInit(JNIEnv* /*env*/, jobject /*thiz*/, jboolean isLowRam) {
    if (!g_engine) {
        g_engine = std::make_unique<zeronex::Engine>(
            std::unique_ptr<zeronex::IRenderer>(zeronex::create_gles3_renderer())
        );
    }
    return g_engine->init(isLowRam == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_zeronex_engine_NativeEngine_nativeResize(JNIEnv* /*env*/, jobject /*thiz*/, jint w, jint h) {
    if (g_engine) g_engine->resize(w, h);
}

JNIEXPORT jstring JNICALL
Java_com_zeronex_engine_NativeEngine_nativeStep(JNIEnv* env, jobject /*thiz*/, jfloat dt) {
    if (!g_engine) return env->NewStringUTF("{}");
    std::string status = g_engine->step(dt);
    return env->NewStringUTF(status.c_str());
}

JNIEXPORT jstring JNICALL
Java_com_zeronex_engine_NativeEngine_nativeDispatchJson(JNIEnv* env, jobject /*thiz*/, jstring jsonCmd) {
    if (!g_engine) return env->NewStringUTF("{\"ok\":false,\"error\":\"Engine not initialized\"}");
    std::string resp = g_engine->dispatch_json(jstr_to_cpp(env, jsonCmd));
    return env->NewStringUTF(resp.c_str());
}

JNIEXPORT void JNICALL
Java_com_zeronex_engine_NativeEngine_nativeTouch(JNIEnv* /*env*/, jobject /*thiz*/, jint action, jfloat x, jfloat y) {
    if (g_engine) g_engine->on_touch(action, x, y);
}

JNIEXPORT void JNICALL
Java_com_zeronex_engine_NativeEngine_nativeShutdown(JNIEnv* /*env*/, jobject /*thiz*/) {
    if (g_engine) g_engine->shutdown();
}

} // extern "C"
