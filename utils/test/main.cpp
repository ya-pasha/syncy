#include <gtest/gtest.h>

#include <iostream>

#include "network_api.hpp"

TEST(SocketMethods, ClientSocketInit) {
    socklen_t server_addr_len = 0;

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    server_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(server_addr_len, 0);
}

TEST(SocketMethods, ClientSocketCheckFields) {
    socket_t csock(socket_t::type_e::CLIENT_SOCKET);

    std::string expected =
        "Socket FD!=-1\n"
        "Socket Type=2\n"
        "My (client) addr=0.0.0.0\n"
        "Server info=0.0.0.0; port=8888\n"
        "Proto=0\n"
        "Family=0\n\0";

    auto calculated = csock.to_string();
    EXPECT_EQ(calculated.size(), expected.size());
    EXPECT_EQ(calculated, expected);
}

TEST(SocketMethods, ClientSocketDestroy) {
    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    csock.close_socket();
    EXPECT_EQ(csock.is_initialized(), false);
}

TEST(SocketMethods, ServerSocketInit) {
    socklen_t client_addr_len = 0;

    socket_t ssock(socket_t::type_e::SERVER_SOCKET);
    EXPECT_EQ(ssock.is_initialized(), true);

    client_addr_len = sizeof(ssock.get_peer_addr());
    EXPECT_GT(client_addr_len, 0);
}

TEST(SocketMethods, ServerSocketCheckFields) {
    socket_t ssock(socket_t::type_e::SERVER_SOCKET);

    std::string expected =
        "Socket FD!=-1\n"
        "Socket Type=4\n"
        "My (server) addr=0.0.0.0; port=8888\n"
        "Client info=0.0.0.0\n"
        "Proto=0\n"
        "Family=0\n\0";

    auto calculated = ssock.to_string();
    EXPECT_EQ(calculated.size(), expected.size());
    EXPECT_EQ(calculated, expected);
}

TEST(SocketMethods, ServerSocketDestroy) {
    socket_t ssock(socket_t::type_e::SERVER_SOCKET);
    EXPECT_EQ(ssock.is_initialized(), true);

    ssock.close_socket();
    EXPECT_EQ(ssock.is_initialized(), false);
}

TEST(NetworkAPIMethods, NetworkAPIDefaultInit) {
    network_api api;
    EXPECT_EQ(api.is_healthy(), false);
}

TEST(NetworkAPIMethods, NetworkAPIForClientInit) {
    network_api capi(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(capi.is_healthy(), true);
}

TEST(NetworkAPIMethods, NetworkAPIForClientDestroy) {
    network_api capi(socket_t::type_e::CLIENT_SOCKET);
    capi.~network_api();
    EXPECT_EQ(capi.is_healthy(), false);
}

TEST(NetworkAPIMethods, NetworkAPIForServerInit) {
    network_api sapi(socket_t::type_e::SERVER_SOCKET);
    EXPECT_EQ(sapi.is_healthy(), true);
}

TEST(NetworkAPIMethods, NetworkAPIForServerDestroy) {
    network_api sapi(socket_t::type_e::SERVER_SOCKET);
    sapi.~network_api();
    EXPECT_EQ(sapi.is_healthy(), false);
}
