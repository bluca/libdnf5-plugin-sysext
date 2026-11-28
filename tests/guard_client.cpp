// SPDX-License-Identifier: LGPL-2.1-or-later

#include "../extension_guard.hpp"

#include <iostream>

int main(int argc, char ** argv) {
    if (argc != 2) {
        return 2;
    }
    try {
        dnf5_sysext::ExtensionGuard outer(argv[1]);
        { dnf5_sysext::ExtensionGuard nested(argv[1]); }
        std::cout << "ready" << std::endl;
        std::cin.get();
    } catch (const std::exception & ex) {
        std::cerr << ex.what() << std::endl;
        return 1;
    }
}
