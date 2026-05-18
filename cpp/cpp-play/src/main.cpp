#include <iostream>

#include "cpp_core/version.hpp"

int main() {
    std::cout << "cpp-play started, core version=" << cloudpvp::core::version() << std::endl;
    std::cout << "healthz: ok" << std::endl;
    return 0;
}
