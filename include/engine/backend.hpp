#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace engine {

enum class BackendKind : std::uint8_t {
    Execution,
    Graphics,
    Audio,
    Input
};

struct BackendInfo {
    std::string id;
    std::string name;
    std::string version;
    BackendKind kind{BackendKind::Execution};
};

struct BackendCapabilities {
    bool windows_api_compatibility{false};
    bool x86_translation{false};
    bool x86_64_translation{false};
    bool vulkan{false};
    bool audio_output{false};
};

class IBackend {
public:
    virtual ~IBackend() = default;
    [[nodiscard]] virtual BackendInfo info() const = 0;
    [[nodiscard]] virtual BackendCapabilities capabilities() const = 0;
    virtual bool initialize(std::string& error) = 0;
    virtual bool start(std::string& error) = 0;
    virtual void stop() noexcept = 0;
};

} // namespace engine
