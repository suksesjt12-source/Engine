#pragma once

#include <cstdint>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace engine {

struct ProcessLaunchSpec {
    // Must be an absolute executable path. No shell parsing is performed.
    std::string executable_path;
    // Arguments exclude argv[0]; the adapter supplies argv[0].
    std::vector<std::string> arguments;
    // Optional absolute working directory.
    std::string working_directory;
    // KEY=VALUE entries applied over the inherited environment.
    std::vector<std::string> environment;
    bool inherit_environment{true};
};

struct ProcessLaunchResult {
    bool started{false};
    std::int64_t process_id{-1};
    int error_code{0};
    std::string error;
};

struct ProcessStatus {
    bool known{false};
    bool running{false};
    int exit_code{-1};
    int terminating_signal{0};
};

class IProcessAdapter {
public:
    virtual ~IProcessAdapter() = default;
    [[nodiscard]] virtual ProcessLaunchResult launch(const ProcessLaunchSpec& spec) = 0;
    [[nodiscard]] virtual ProcessStatus poll(std::int64_t process_id) = 0;
    [[nodiscard]] virtual bool terminate(std::int64_t process_id, int signal_number) = 0;
};

// POSIX process boundary for Linux/Android. The adapter launches exactly the
// executable supplied by the caller; it does not guess Wine/FEX command lines.
class PosixProcessAdapter final : public IProcessAdapter {
public:
    [[nodiscard]] ProcessLaunchResult launch(const ProcessLaunchSpec& spec) override;
    [[nodiscard]] ProcessStatus poll(std::int64_t process_id) override;
    [[nodiscard]] bool terminate(std::int64_t process_id, int signal_number) override;

private:
    std::mutex children_mutex_;
    std::set<std::int64_t> owned_children_;
};

} // namespace engine
