#pragma once

#include <cstdint>
#include <string>

namespace engine {

struct RuntimeConfig {
    std::string working_directory;
    std::string environment_directory;
    std::uint32_t log_level{2};
    bool enable_audio{true};
    bool enable_vulkan{true};
};

} // namespace engine
