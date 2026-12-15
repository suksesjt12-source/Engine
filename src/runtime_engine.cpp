#include "engine/runtime_engine.hpp"

namespace engine {

RuntimeEngine::RuntimeEngine(RuntimeConfig config,
                             std::shared_ptr<IBackend> execution,
                             std::shared_ptr<IBackend> graphics)
    : config_(std::move(config)),
      execution_(std::move(execution)),
      graphics_(std::move(graphics)) {}

RuntimeEngine::~RuntimeEngine() {
    stop();
}

bool RuntimeEngine::initialize(std::string& error) {
    if (state_ != RuntimeState::Created) {
        error = "Runtime can only be initialized once.";
        return false;
    }
    if (!execution_ || !graphics_) {
        error = "Execution and graphics backends are required.";
        state_ = RuntimeState::Failed;
        return false;
    }
    if (execution_->info().kind != BackendKind::Execution ||
        graphics_->info().kind != BackendKind::Graphics) {
        error = "Backend kind does not match its runtime slot.";
        state_ = RuntimeState::Failed;
        return false;
    }
    if (!execution_->initialize(error)) {
        state_ = RuntimeState::Failed;
        return false;
    }
    if (!graphics_->initialize(error)) {
        execution_->stop();
        state_ = RuntimeState::Failed;
        return false;
    }
    state_ = RuntimeState::Initialized;
    return true;
}

bool RuntimeEngine::start(std::string& error) {
    if (state_ != RuntimeState::Initialized) {
        error = "Runtime must be initialized before start.";
        return false;
    }
    if (!execution_->start(error)) {
        state_ = RuntimeState::Failed;
        graphics_->stop();
        return false;
    }
    if (!graphics_->start(error)) {
        execution_->stop();
        graphics_->stop();
        state_ = RuntimeState::Failed;
        return false;
    }
    state_ = RuntimeState::Running;
    return true;
}

void RuntimeEngine::stop() noexcept {
    if (graphics_) graphics_->stop();
    if (execution_) execution_->stop();
    if (state_ != RuntimeState::Created && state_ != RuntimeState::Failed) {
        state_ = RuntimeState::Stopped;
    }
}

RuntimeState RuntimeEngine::state() const noexcept {
    return state_;
}

const RuntimeConfig& RuntimeEngine::config() const noexcept {
    return config_;
}

} // namespace engine
