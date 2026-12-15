#include "engine/process_adapter.hpp"

#include <cerrno>
#include <climits>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace engine {
namespace {

bool contains_nul(const std::string& value) {
    return value.find('\0') != std::string::npos;
}

bool is_absolute_path(const std::string& value) {
    return !value.empty() && value.front() == '/' && !contains_nul(value);
}

std::string system_error(const char* operation, int error_code) {
    return std::string(operation) + ": " + std::strerror(error_code);
}

bool build_environment(const ProcessLaunchSpec& spec,
                       std::vector<std::string>& storage,
                       std::string& error) {
    std::map<std::string, std::string> values;
    if (spec.inherit_environment && environ != nullptr) {
        for (char** item = environ; *item != nullptr; ++item) {
            const std::string entry(*item);
            const auto separator = entry.find('=');
            if (separator != std::string::npos && separator != 0) {
                values[entry.substr(0, separator)] = entry.substr(separator + 1);
            }
        }
    }

    for (const auto& entry : spec.environment) {
        if (contains_nul(entry)) {
            error = "Environment entry contains a NUL byte.";
            return false;
        }
        const auto separator = entry.find('=');
        if (separator == std::string::npos || separator == 0) {
            error = "Environment entries must use KEY=VALUE format.";
            return false;
        }
        values[entry.substr(0, separator)] = entry.substr(separator + 1);
    }

    storage.reserve(values.size());
    for (const auto& [key, value] : values) {
        storage.push_back(key + "=" + value);
    }
    return true;
}

} // namespace

ProcessLaunchResult PosixProcessAdapter::launch(const ProcessLaunchSpec& spec) {
    ProcessLaunchResult result;
    if (!is_absolute_path(spec.executable_path)) {
        result.error = "Executable path must be absolute and contain no NUL byte.";
        return result;
    }
    if (!spec.working_directory.empty() && !is_absolute_path(spec.working_directory)) {
        result.error = "Working directory must be absolute and contain no NUL byte.";
        return result;
    }
    for (const auto& argument : spec.arguments) {
        if (contains_nul(argument)) {
            result.error = "An argument contains a NUL byte.";
            return result;
        }
    }

    std::vector<std::string> environment_storage;
    if (!build_environment(spec, environment_storage, result.error)) {
        return result;
    }

    std::vector<char*> argv;
    argv.reserve(spec.arguments.size() + 2);
    argv.push_back(const_cast<char*>(spec.executable_path.c_str()));
    for (const auto& argument : spec.arguments) {
        argv.push_back(const_cast<char*>(argument.c_str()));
    }
    argv.push_back(nullptr);

    std::vector<char*> envp;
    envp.reserve(environment_storage.size() + 1);
    for (auto& entry : environment_storage) {
        envp.push_back(entry.data());
    }
    envp.push_back(nullptr);

    const char* executable = spec.executable_path.c_str();
    const char* working_directory = spec.working_directory.empty()
        ? nullptr : spec.working_directory.c_str();
    char** argv_data = argv.data();
    char** envp_data = envp.data();

    int error_pipe[2];
    if (pipe(error_pipe) != 0) {
        result.error_code = errno;
        result.error = system_error("pipe", result.error_code);
        return result;
    }
    const int flags = fcntl(error_pipe[1], F_GETFD);
    if (flags < 0 || fcntl(error_pipe[1], F_SETFD, flags | FD_CLOEXEC) < 0) {
        result.error_code = errno;
        result.error = system_error("fcntl", result.error_code);
        close(error_pipe[0]);
        close(error_pipe[1]);
        return result;
    }

    const pid_t child = fork();
    if (child < 0) {
        result.error_code = errno;
        result.error = system_error("fork", result.error_code);
        close(error_pipe[0]);
        close(error_pipe[1]);
        return result;
    }

    if (child == 0) {
        close(error_pipe[0]);
        if (working_directory != nullptr && chdir(working_directory) != 0) {
            const int child_error = errno;
            const ssize_t ignored_write = write(error_pipe[1], &child_error, sizeof(child_error));
            (void)ignored_write;
            _exit(127);
        }
        execve(executable, argv_data, envp_data);
        const int child_error = errno;
        const ssize_t ignored_write = write(error_pipe[1], &child_error, sizeof(child_error));
            (void)ignored_write;
        _exit(127);
    }

    close(error_pipe[1]);
    int child_error = 0;
    ssize_t bytes_read;
    do {
        bytes_read = read(error_pipe[0], &child_error, sizeof(child_error));
    } while (bytes_read < 0 && errno == EINTR);
    const int read_error = errno;
    close(error_pipe[0]);

    if (bytes_read > 0) {
        int ignored_status = 0;
        while (waitpid(child, &ignored_status, 0) < 0 && errno == EINTR) {}
        result.error_code = bytes_read == static_cast<ssize_t>(sizeof(child_error))
            ? child_error : EIO;
        result.error = system_error("child process setup/exec", result.error_code);
        return result;
    }
    if (bytes_read < 0) {
        result.error_code = read_error;
        result.error = system_error("read(exec status)", result.error_code);
        (void)kill(child, SIGKILL);
        int ignored_status = 0;
        while (waitpid(child, &ignored_status, 0) < 0 && errno == EINTR) {}
        return result;
    }

    result.started = true;
    result.process_id = static_cast<std::int64_t>(child);
    {
        std::lock_guard<std::mutex> lock(children_mutex_);
        owned_children_.insert(result.process_id);
    }
    return result;
}

ProcessStatus PosixProcessAdapter::poll(std::int64_t process_id) {
    ProcessStatus result;
    if (process_id <= 0 || process_id > static_cast<std::int64_t>(INT_MAX)) {
        return result;
    }

    std::lock_guard<std::mutex> lock(children_mutex_);
    if (owned_children_.find(process_id) == owned_children_.end()) {
        return result;
    }

    int status = 0;
    pid_t waited;
    do {
        waited = waitpid(static_cast<pid_t>(process_id), &status, WNOHANG);
    } while (waited < 0 && errno == EINTR);
    if (waited == 0) {
        result.known = true;
        result.running = true;
        return result;
    }
    if (waited < 0) {
        return result;
    }

    owned_children_.erase(process_id);
    result.known = true;
    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.terminating_signal = WTERMSIG(status);
    }
    return result;
}

bool PosixProcessAdapter::terminate(std::int64_t process_id, int signal_number) {
    if (process_id <= 0 || process_id > static_cast<std::int64_t>(INT_MAX) ||
        signal_number <= 0) {
        return false;
    }
    std::lock_guard<std::mutex> lock(children_mutex_);
    if (owned_children_.find(process_id) == owned_children_.end()) {
        return false;
    }
    return kill(static_cast<pid_t>(process_id), signal_number) == 0;
}

} // namespace engine
