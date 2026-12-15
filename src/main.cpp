#include "engine/runtime_engine.hpp"

#include <iostream>
#include <string_view>

#ifndef ENGINE_RUNTIME_VERSION
#define ENGINE_RUNTIME_VERSION "unknown"
#endif

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "Engine Runtime " << ENGINE_RUNTIME_VERSION << "\\n";
        return 0;
    }
    std::cout << "Engine Runtime " << ENGINE_RUNTIME_VERSION << "\\n"
              << "Runtime core and diagnostic interfaces are available.\\n"
              << "A compatible Wine/FEX runtime package and graphics backend are still required.\\n"
              << "Use --version for version information.\\n";
    return 0;
}
