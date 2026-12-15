#include "engine/runtime_engine.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "Engine Runtime 0.1.0 (core scaffold)\\n";
        return 0;
    }
    std::cout << "Engine Runtime 0.1.0\\n"
              << "This build contains the runtime-core scaffold only.\\n"
              << "No Windows execution or graphics backend is bundled yet.\\n"
              << "Use --version for version information.\\n";
    return 0;
}
