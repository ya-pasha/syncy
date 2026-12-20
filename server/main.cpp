#include <iostream>

#include "server.hpp"

int main() {
    try {
        server_t server;
        std::cout << __PRETTY_FUNCTION__ << ": server is waiting for clients" << std::endl;

        server.start();

    } catch (std::exception& err) {
        std::cerr << "Unexpected exception: " << err.what() << std::endl;
        return -1;
    }

    return 0;
}
