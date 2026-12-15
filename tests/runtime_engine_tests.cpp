#include "engine/runtime_engine.hpp"

#include <cassert>
#include <memory>
#include <string>

class MockBackend final : public engine::IBackend {
public:
    explicit MockBackend(engine::BackendKind kind) {
        info_.id = "mock";
        info_.name = "Mock backend";
        info_.version = "test";
        info_.kind = kind;
    }

    engine::BackendInfo info() const override { return info_; }
    engine::BackendCapabilities capabilities() const override { return {}; }
    bool initialize(std::string&) override { initialized = true; return true; }
    bool start(std::string&) override { started = true; return true; }
    void stop() noexcept override { stopped = true; }

    engine::BackendInfo info_;
    bool initialized{false};
    bool started{false};
    bool stopped{false};
};

int main() {
    auto execution = std::make_shared<MockBackend>(engine::BackendKind::Execution);
    auto graphics = std::make_shared<MockBackend>(engine::BackendKind::Graphics);
    engine::RuntimeEngine runtime({}, execution, graphics);
    std::string error;

    assert(runtime.state() == engine::RuntimeState::Created);
    assert(!runtime.start(error));
    assert(runtime.initialize(error));
    assert(runtime.state() == engine::RuntimeState::Initialized);
    assert(execution->initialized && graphics->initialized);
    assert(runtime.start(error));
    assert(runtime.state() == engine::RuntimeState::Running);
    assert(execution->started && graphics->started);
    runtime.stop();
    assert(runtime.state() == engine::RuntimeState::Stopped);
    assert(execution->stopped && graphics->stopped);

    engine::RuntimeEngine invalid({}, nullptr, nullptr);
    assert(!invalid.initialize(error));
    assert(invalid.state() == engine::RuntimeState::Failed);
    return 0;
}
