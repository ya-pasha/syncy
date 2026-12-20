#include <iostream>

#include "client.hpp"

int main() {

    try {
        client_t client;
        client.start();

    } catch (std::exception& err) {
        std::cerr << "Unexpected exception: " << err.what() << std::endl;
    }
    return 0;
}
