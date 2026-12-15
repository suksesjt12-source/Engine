#pragma once

#include "engine/backend.hpp"
#include "engine/runtime_config.hpp"

#include <memory>
#include <string>

namespace engine {

enum class RuntimeState {
    Created,
    Initialized,
    Running,
    Stopped,
    Failed
};

class RuntimeEngine final {
public:
    RuntimeEngine(RuntimeConfig config,
                  std::shared_ptr<IBackend> execution,
                  std::shared_ptr<IBackend> graphics);
    ~RuntimeEngine();

    RuntimeEngine(const RuntimeEngine&) = delete;
    RuntimeEngine& operator=(const RuntimeEngine&) = delete;

    bool initialize(std::string& error);
    bool start(std::string& error);
    void stop() noexcept;

    [[nodiscard]] RuntimeState state() const noexcept;
    [[nodiscard]] const RuntimeConfig& config() const noexcept;

private:
    RuntimeConfig config_;
    std::shared_ptr<IBackend> execution_;
    std::shared_ptr<IBackend> graphics_;
    RuntimeState state_{RuntimeState::Created};
};

} // namespace engine
