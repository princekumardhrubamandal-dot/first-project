#include "zeronex/engine.hpp"
#include <cassert>
#include <iostream>
#include <memory>

int main() {
    using namespace zeronex;

    Engine engine(std::make_unique<NullRenderer>());
    assert(engine.init(true));

    // 1. Default demo scene exists and serializes cleanly
    auto initResp = JsonParser::parse(engine.dispatch_json("{\"cmd\":\"get_scene\"}"));
    assert(initResp && initResp->get("ok").as_bool());
    assert(engine.active_scene().entities.size() >= 3);

    // 2. Add entity + Undo + Redo
    size_t countBefore = engine.active_scene().entities.size();
    auto addResp = JsonParser::parse(engine.dispatch_json("{\"cmd\":\"add_entity\",\"name\":\"TestCube\",\"kind\":\"Box3D\"}"));
    assert(addResp && addResp->get("ok").as_bool());
    assert(engine.active_scene().entities.size() == countBefore + 1);
    assert(engine.undo());
    assert(engine.active_scene().entities.size() == countBefore);
    assert(engine.redo());
    assert(engine.active_scene().entities.size() == countBefore + 1);

    // 3. Runtime physics gravity + Play/Stop state snapshot restoration
    float startY = engine.active_scene().entities[1].position.y;
    engine.dispatch_json("{\"cmd\":\"play\"}");
    assert(engine.is_playing());
    for (int i = 0; i < 30; ++i) {
        engine.step(0.016f);
    }
    assert(engine.active_scene().entities[1].position.y != startY);

    engine.dispatch_json("{\"cmd\":\"stop\"}");
    assert(!engine.is_playing());
    assert(engine.active_scene().entities[1].position.y == startY);

    engine.shutdown();
    std::cout << "All ZeroNex C++20 core tests passed.\n";
    return 0;
}
